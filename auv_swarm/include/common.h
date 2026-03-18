#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#define NUM_DRONES        3
#define MISSION_MAP_PATH  "logs/mission.map"
#define FIFO_PATH         "/tmp/external_comms"
#define MAX_COORD_LEN     64

typedef struct {
    int   drone_id;
    float x;
    float y;
    float depth;
} Coordinate;

#define CHECK(call, msg)          \
    do {                          \
        if ((call) == -1) {       \
            perror(msg);          \
            exit(EXIT_FAILURE);   \
        }                         \
    } while (0)

#endif /* COMMON_H */
