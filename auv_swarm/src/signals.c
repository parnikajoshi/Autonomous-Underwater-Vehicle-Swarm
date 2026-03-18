#include <signal.h>
#include <sys/wait.h>
#include "../include/common.h"
#include "../include/signals.h"
#include "../include/fifo.h"

/* ── Global state accessible by handlers ── */
volatile sig_atomic_t g_shutdown = 0;

static pid_t  *g_drone_pids    = NULL;
static int     g_num_drones    = 0;
static int     g_pipe_read_fd  = -1;
static int     g_map_fd        = -1;

/* ── SIGINT handler: safe shutdown ── */
static void handle_sigint(int sig)
{
    (void)sig; /* suppress unused warning */

    /* Use write() — printf is not async-signal-safe */
    const char msg[] = "\n[MotherShip] SIGINT received. "
                       "Shutting down safely...\n";
    write(STDOUT_FILENO, msg, sizeof(msg) - 1);

    /* Kill all drone children */
    for (int i = 0; i < g_num_drones; i++) {
        if (g_drone_pids[i] > 0) {
            kill(g_drone_pids[i], SIGTERM);
        }
    }

    /* Close open file descriptors */
    if (g_pipe_read_fd != -1) close(g_pipe_read_fd);
    if (g_map_fd       != -1) close(g_map_fd);

    /* Remove FIFO from filesystem */
    unlink(FIFO_PATH);

    const char done[] = "[MotherShip] Cleanup done. Goodbye.\n";
    write(STDOUT_FILENO, done, sizeof(done) - 1);

    g_shutdown = 1;
    _exit(EXIT_SUCCESS);
}

/* ── SIGUSR1 handler: return to base ── */
static void handle_sigusr1(int sig)
{
    (void)sig;

    const char msg[] = "[MotherShip] SIGUSR1 received. "
                       "Ordering drones to return to base...\n";
    write(STDOUT_FILENO, msg, sizeof(msg) - 1);

    /* Forward SIGUSR1 to all drone children */
    for (int i = 0; i < g_num_drones; i++) {
        if (g_drone_pids[i] > 0) {
            kill(g_drone_pids[i], SIGUSR1);
        }
    }
}

/* ── Register both handlers using sigaction ── */
void signals_setup(pid_t *drone_pids, int num_drones,
                   int pipe_read_fd, int map_fd)
{
    g_drone_pids   = drone_pids;
    g_num_drones   = num_drones;
    g_pipe_read_fd = pipe_read_fd;
    g_map_fd       = map_fd;

    struct sigaction sa_int, sa_usr1;

    /* SIGINT handler */
    memset(&sa_int, 0, sizeof(sa_int));
    sa_int.sa_handler = handle_sigint;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = 0;
    if (sigaction(SIGINT, &sa_int, NULL) == -1) {
        perror("sigaction SIGINT failed");
        exit(EXIT_FAILURE);
    }

    /* SIGUSR1 handler */
    memset(&sa_usr1, 0, sizeof(sa_usr1));
    sa_usr1.sa_handler = handle_sigusr1;
    sigemptyset(&sa_usr1.sa_mask);
    sa_usr1.sa_flags = 0;
    if (sigaction(SIGUSR1, &sa_usr1, NULL) == -1) {
        perror("sigaction SIGUSR1 failed");
        exit(EXIT_FAILURE);
    }

    printf("[MotherShip] Signal handlers registered"
           " (SIGINT, SIGUSR1).\n");
}
