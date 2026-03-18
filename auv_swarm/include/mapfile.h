#ifndef MAPFILE_H
#define MAPFILE_H

#include "common.h"

/* Opens/creates mission.map, returns fd. Caller must close. */
int  mapfile_open(void);

/* Returns 1 if coord already exists in file, 0 otherwise. */
int  mapfile_is_duplicate(int fd, const Coordinate *coord);

/* Writes coord to end of file (call after duplicate check). */
void mapfile_write_coord(int fd, const Coordinate *coord);

/* Pretty-prints the entire mission.map to stdout. */
void mapfile_print_all(void);

#endif /* MAPFILE_H */
