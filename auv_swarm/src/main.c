#include <sys/wait.h>
#include "../include/common.h"
#include "../include/fifo.h"
#include "../include/drone.h"
#include "../include/mapfile.h"
#include "../include/signals.h"

int main(void)
{
    printf("==============================================\n");
    printf("  AUV Swarm Simulation — Mother Ship Online  \n");
    printf("==============================================\n");

    /* Allow drone count override via environment variable */
    int num_drones = NUM_DRONES;
    const char *env = getenv("AUV_NUM_DRONES");
    if (env != NULL) {
        int n = atoi(env);
        if (n > 0 && n <= 10) {
            num_drones = n;
            printf("[MotherShip] Drone count overridden to %d (stress test)\n",
                   num_drones);
        }
    }

    fifo_create();

    int pipe_fd[2];
    CHECK(pipe(pipe_fd), "pipe creation failed");

    /* Allocate pid array dynamically based on num_drones */
    pid_t *pids = malloc(sizeof(pid_t) * num_drones);
    if (pids == NULL) {
        perror("malloc failed");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < num_drones; i++) {
        pids[i] = fork();
        if (pids[i] < 0) {
            perror("fork failed");
            free(pids);
            exit(EXIT_FAILURE);
        }
        if (pids[i] == 0) {
            close(pipe_fd[0]);
            run_drone(i, pipe_fd[1]);
        }
        printf("[MotherShip] Spawned Drone %d with PID=%d\n", i, pids[i]);
    }

    close(pipe_fd[1]);

    int map_fd = mapfile_open();
    signals_setup(pids, num_drones, pipe_fd[0], map_fd);

    /* Wait for all drones */
    for (int i = 0; i < num_drones; i++) {
        int status;
        waitpid(pids[i], &status, 0);
    }

    /* Read coords from pipe → log to file */
    printf("[MotherShip] Reading coordinates from pipe...\n");
    Coordinate coord;
    ssize_t bytes;

    while ((bytes = read(pipe_fd[0], &coord, sizeof(Coordinate))) > 0) {
        if (bytes != (ssize_t)sizeof(Coordinate)) {
            fprintf(stderr, "[MotherShip] Partial read\n");
            break;
        }
        printf("[MotherShip] Received → Drone=%d x=%.1f y=%.1f depth=%.1f\n",
               coord.drone_id, coord.x, coord.y, coord.depth);

        if (mapfile_is_duplicate(map_fd, &coord)) {
            printf("[MotherShip] Duplicate from Drone %d — skipping.\n",
                   coord.drone_id);
        } else {
            mapfile_write_coord(map_fd, &coord);
            printf("[MotherShip] Coord logged to mission.map.\n");
        }
    }
    close(pipe_fd[0]);
    close(map_fd);

    mapfile_print_all();

    fifo_listen();
    fifo_cleanup();

    free(pids);
    printf("[MotherShip] Shutdown complete.\n");
    return 0;
}
