#include <fcntl.h>
#include <sys/stat.h>
#include "../include/common.h"
#include "../include/mapfile.h"

/* Open or create mission.map for read+write */
int mapfile_open(void)
{
    int fd = open(MISSION_MAP_PATH,
                  O_RDWR | O_CREAT,
                  S_IRUSR | S_IWUSR | S_IRGRP);
    if (fd == -1) {
        perror("mapfile open failed");
        exit(EXIT_FAILURE);
    }
    return fd;
}

/* Scan all existing coords for a duplicate.
 * Rewinds to start, reads struct-by-struct. */
int mapfile_is_duplicate(int fd, const Coordinate *coord)
{
    /* Rewind to beginning of file */
    if (lseek(fd, 0, SEEK_SET) == -1) {
        perror("lseek to start failed");
        return 0;
    }

    Coordinate existing;
    ssize_t bytes;

    while ((bytes = read(fd, &existing, sizeof(Coordinate))) > 0) {
        if (bytes != (ssize_t)sizeof(Coordinate)) {
            fprintf(stderr, "[MapFile] Partial read — file may be corrupt\n");
            break;
        }
        /* Compare all fields */
        if (existing.drone_id == coord->drone_id &&
            existing.x        == coord->x        &&
            existing.y        == coord->y        &&
            existing.depth    == coord->depth) {
            return 1; /* duplicate found */
        }
    }
    return 0; /* not a duplicate */
}

/* Seek to end of file and append the coordinate */
void mapfile_write_coord(int fd, const Coordinate *coord)
{
    if (lseek(fd, 0, SEEK_END) == -1) {
        perror("lseek to end failed");
        return;
    }

    ssize_t bytes = write(fd, coord, sizeof(Coordinate));
    if (bytes != (ssize_t)sizeof(Coordinate)) {
        perror("mapfile write failed");
    }
}

/* Re-open file read-only and print all logged coords */
void mapfile_print_all(void)
{
    int fd = open(MISSION_MAP_PATH, O_RDONLY);
    if (fd == -1) {
        perror("mapfile_print_all open failed");
        return;
    }

    printf("\n[MotherShip] ── Mission Map ──────────────────\n");

    Coordinate coord;
    ssize_t bytes;
    int count = 0;

    while ((bytes = read(fd, &coord, sizeof(Coordinate))) > 0) {
        if (bytes != (ssize_t)sizeof(Coordinate)) break;
        printf("  [%02d] Drone=%d  x=%6.1f  y=%6.1f  depth=%6.1f\n",
               ++count, coord.drone_id, coord.x, coord.y, coord.depth);
    }

    if (count == 0)
        printf("  (no coordinates logged)\n");

    printf("[MotherShip] ── Total: %d coordinate(s) ──────\n\n", count);

    close(fd);
}
