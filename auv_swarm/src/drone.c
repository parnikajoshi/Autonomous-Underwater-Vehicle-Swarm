#include <signal.h>
#include <pthread.h>
#include <time.h>
#include <sys/wait.h>
#include "../include/common.h"
#include "../include/drone.h"

/* ── SIGUSR1 handler for drone process ── */
static void drone_handle_sigusr1(int sig)
{
    (void)sig;
    char msg[64];
    int len = snprintf(msg, sizeof(msg),
                       "[Drone] PID=%d returning to base!\n", getpid());
    write(STDOUT_FILENO, msg, len);
}

/* ── Thread 1: Sonar Scanning ── */
static void *sonar_thread(void *arg)
{
    DroneState *state = (DroneState *)arg;

    Coordinate coord;
    coord.drone_id = state->drone_id;
    coord.x        = (float)(rand() % 1000) / 10.0f;
    coord.y        = (float)(rand() % 1000) / 10.0f;
    coord.depth    = (float)(rand() % 500)  / 10.0f;

    printf("[Drone %d][Sonar ] Scanned → x=%.1f y=%.1f depth=%.1f\n",
           state->drone_id, coord.x, coord.y, coord.depth);

    /* Write coordinate to pipe */
    pthread_mutex_lock(state->pipe_mutex);

    ssize_t bytes = write(state->write_fd, &coord, sizeof(Coordinate));
    if (bytes != (ssize_t)sizeof(Coordinate))
        perror("sonar pipe write failed");

    /* Signal battery thread that sonar is done */
    state->sonar_done = 1;
    pthread_cond_signal(state->sonar_done_cond);

    pthread_mutex_unlock(state->pipe_mutex);

    printf("[Drone %d][Sonar ] Coordinate sent. Battery thread notified.\n",
           state->drone_id);
    return NULL;
}

/* ── Thread 2: Battery Management ── */
static void *battery_thread(void *arg)
{
    DroneState *state = (DroneState *)arg;

    /* Wait until sonar has fired before draining battery */
    pthread_mutex_lock(state->pipe_mutex);
    while (state->sonar_done == 0) {
        printf("[Drone %d][Battery] Waiting for sonar to complete...\n",
               state->drone_id);
        pthread_cond_wait(state->sonar_done_cond, state->pipe_mutex);
    }
    pthread_mutex_unlock(state->pipe_mutex);

    printf("[Drone %d][Battery] Sonar confirmed — starting battery drain.\n",
           state->drone_id);

    for (int i = 0; i < 3; i++) {
        sleep(1);
        pthread_mutex_lock(state->pipe_mutex);
        state->battery -= 10;
        printf("[Drone %d][Battery] Level: %d%%\n",
               state->drone_id, state->battery);
        pthread_mutex_unlock(state->pipe_mutex);
    }

    if (state->battery <= 70)
        printf("[Drone %d][Battery] Warning: battery draining.\n",
               state->drone_id);
    return NULL;
}

/* ── Thread 3: Propulsion Simulation ── */
static void *propulsion_thread(void *arg)
{
    DroneState *state = (DroneState *)arg;

    for (int i = 0; i < 3; i++) {
        sleep(1);
        state->x += (float)(rand() % 10) / 10.0f;
        state->y += (float)(rand() % 10) / 10.0f;
        printf("[Drone %d][Propulsion] Moved to x=%.1f y=%.1f\n",
               state->drone_id, state->x, state->y);
    }
    return NULL;
}

/* ── Run drone_helper via exec (Drone 0 only) ── */
static void run_diagnostic(int drone_id)
{
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork for exec failed");
        return;
    }

    if (pid == 0) {
        /* Sub-child: replace image with drone_helper binary */
        char id_str[8];
        snprintf(id_str, sizeof(id_str), "%d", drone_id);
        execl("./drone_helper", "drone_helper", id_str, NULL);

        /* execl only returns on failure */
        perror("execl failed");
        _exit(EXIT_FAILURE);
    }

    /* Parent (drone process): wait for helper to finish */
    int status;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status))
        printf("[Drone %d] Diagnostic complete (exit=%d).\n",
               drone_id, WEXITSTATUS(status));
}

/* ── Drone entry point ── */
void run_drone(int drone_id, int write_fd)
{
    srand(time(NULL) ^ (drone_id * 99991));

    /* Register SIGUSR1 */
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = drone_handle_sigusr1;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGUSR1, &sa, NULL);

    /* Drone 0 runs exec-based diagnostic first */
    if (drone_id == 0)
        run_diagnostic(drone_id);

    /* Init sync primitives */
    pthread_mutex_t pipe_mutex      = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t  sonar_done_cond = PTHREAD_COND_INITIALIZER;

    DroneState state = {
        .drone_id        = drone_id,
        .write_fd        = write_fd,
        .pipe_mutex      = &pipe_mutex,
        .sonar_done_cond = &sonar_done_cond,
        .sonar_done      = 0,
        .battery         = 100,
        .x               = 0.0f,
        .y               = 0.0f
    };

    printf("[Drone %d] PID=%d launching 3 threads...\n",
           drone_id, getpid());

    pthread_t t_sonar, t_battery, t_propulsion;

    if (pthread_create(&t_sonar,      NULL, sonar_thread,      &state) != 0 ||
        pthread_create(&t_battery,    NULL, battery_thread,    &state) != 0 ||
        pthread_create(&t_propulsion, NULL, propulsion_thread, &state) != 0) {
        perror("pthread_create failed");
        exit(EXIT_FAILURE);
    }

    pthread_join(t_sonar,      NULL);
    pthread_join(t_battery,    NULL);
    pthread_join(t_propulsion, NULL);

    pthread_mutex_destroy(&pipe_mutex);
    pthread_cond_destroy(&sonar_done_cond);
    close(write_fd);

    printf("[Drone %d] All threads done. Exiting.\n", drone_id);
    exit(EXIT_SUCCESS);
}
