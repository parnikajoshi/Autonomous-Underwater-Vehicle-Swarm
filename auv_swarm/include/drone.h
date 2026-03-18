#ifndef DRONE_H
#define DRONE_H

#include <pthread.h>
#include "../include/common.h"

typedef struct {
    int              drone_id;
    int              write_fd;
    pthread_mutex_t *pipe_mutex;
    pthread_cond_t  *sonar_done_cond;  /* NEW: signals battery thread */
    int              sonar_done;       /* NEW: flag — sonar finished */
    int              battery;
    float            x;
    float            y;
} DroneState;

void run_drone(int drone_id, int write_fd);

#endif /* DRONE_H */
