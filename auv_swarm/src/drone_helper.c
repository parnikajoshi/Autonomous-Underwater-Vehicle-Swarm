#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>

/* Standalone binary — launched via execl() from Drone 0.
 * Simulates a startup diagnostic check. */
int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "[DroneHelper] Usage: drone_helper <drone_id>\n");
        return EXIT_FAILURE;
    }

    int drone_id = atoi(argv[1]);

    printf("[DroneHelper] PID=%d — Running diagnostics for Drone %d\n",
           getpid(), drone_id);
    printf("[DroneHelper] Checking sonar array...  OK\n");
    printf("[DroneHelper] Checking propulsion...   OK\n");
    printf("[DroneHelper] Checking battery cell...  OK\n");
    printf("[DroneHelper] Drone %d is mission-ready.\n", drone_id);

    return EXIT_SUCCESS;
}
