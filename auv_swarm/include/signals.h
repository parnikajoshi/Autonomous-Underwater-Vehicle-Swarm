#ifndef SIGNALS_H
#define SIGNALS_H

#include "common.h"

/* Global shutdown flag — checked by main loop */
extern volatile sig_atomic_t g_shutdown;

/* Call once at startup to register all handlers */
void signals_setup(pid_t *drone_pids, int num_drones,
                   int pipe_read_fd, int map_fd);

#endif /* SIGNALS_H */
