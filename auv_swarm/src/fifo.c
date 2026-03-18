#include <fcntl.h>
#include <sys/stat.h>
#include "../include/common.h"
#include "../include/fifo.h"

void fifo_create(void)
{
    if (mkfifo(FIFO_PATH, 0666) == -1 && errno != EEXIST) {
        perror("mkfifo failed");
        exit(EXIT_FAILURE);
    }
    printf("[MotherShip] FIFO ready at %s\n", FIFO_PATH);
}

void fifo_listen(void)
{
    printf("[MotherShip] Waiting for external command (15s timeout)...\n");
    printf("[MotherShip] Run in another terminal: "
           "echo \"RETURN\" > %s\n", FIFO_PATH);

    /* O_NONBLOCK — don't hang if no writer yet */
    int fd = -1;
    int retries = 15;   /* wait up to 15 seconds */

    while (retries-- > 0) {
        fd = open(FIFO_PATH, O_RDONLY | O_NONBLOCK);
        if (fd != -1) break;
        sleep(1);
    }

    if (fd == -1) {
        printf("[MotherShip] FIFO timeout — no command received.\n");
        return;
    }

    char buf[MAX_COORD_LEN];
    memset(buf, 0, sizeof(buf));
    ssize_t bytes = -1;
    retries = 15;

    /* Poll for data with timeout */
    while (retries-- > 0) {
        bytes = read(fd, buf, sizeof(buf) - 1);
        if (bytes > 0) break;          /* got data */
        if (bytes == 0) break;         /* writer closed */
        if (errno == EAGAIN) {         /* no data yet — try again */
            sleep(1);
            continue;
        }
        perror("FIFO read failed");
        break;
    }

    close(fd);

    if (bytes <= 0) {
        printf("[MotherShip] FIFO timeout — no command received.\n");
        return;
    }

    buf[strcspn(buf, "\n")] = '\0';
    printf("[MotherShip] External command received: \"%s\"\n", buf);

    if (strcmp(buf, "RETURN") == 0)
        printf("[MotherShip] RETURN command acknowledged."
               " Drones returning to base.\n");
    else
        printf("[MotherShip] Unknown command: \"%s\"\n", buf);
}

void fifo_cleanup(void)
{
    if (unlink(FIFO_PATH) == -1 && errno != ENOENT)
        perror("FIFO unlink failed");
    else
        printf("[MotherShip] FIFO cleaned up.\n");
}
