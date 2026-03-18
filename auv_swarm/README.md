# AUV Swarm Simulation

A Linux systems programming project in C demonstrating POSIX APIs,
IPC mechanisms, multi-threading, and signal handling through an
Autonomous Underwater Vehicle swarm simulation.

---

## Scenario Summary

A Mother Ship process controls a swarm of underwater drones (AUVs).
Each drone scans the ocean floor, simulates battery drain and
propulsion, and reports coordinates back to the Mother Ship via a
pipe. The Mother Ship logs all unique coordinates to a persistent
mission map file. An operator can send external commands via a FIFO,
and signals allow safe shutdown or recall of all drones.

---

## Architecture
```
Mother Ship (Parent Process)
    │
    ├── fork() × N ──► Drone 0..N (Child Processes)
    │                       │
    │                       ├── execl() → drone_helper (diagnostic)
    │                       │
    │                       ├── Sonar Thread    → pipe → MotherShip
    │                       ├── Battery Thread  (cond_wait on sonar)
    │                       └── Propulsion Thread
    │
    ├── pipe       ← coordinate data from drones
    ├── FIFO       ← external commands (RETURN)
    ├── mission.map← logged coordinates (File I/O)
    └── signals    ← SIGINT (shutdown), SIGUSR1 (return to base)
```

---

## Project Structure
```
auv_swarm/
├── Makefile
├── README.md
├── include/
│   ├── common.h       # shared structs, macros, constants
│   ├── drone.h        # DroneState, thread declarations
│   ├── fifo.h         # FIFO API
│   ├── mapfile.h      # File I/O API
│   └── signals.h      # signal handler API
├── src/
│   ├── main.c         # Mother Ship — entry point
│   ├── drone.c        # drone process + 3 threads
│   ├── drone_helper.c # standalone exec target
│   ├── fifo.c         # FIFO create/listen/cleanup
│   ├── mapfile.c      # mission.map read/write/lseek
│   ├── signals.c      # sigaction handlers
│   └── utils.c        # shared utilities
└── logs/
    └── mission.map    # generated at runtime
```

---

## Build Steps
```bash
# Build all binaries
make all

# Clean build artifacts
make clean
```

---

## Run Instructions
```bash
# Normal run (3 drones)
make run

# Stress test (6 drones)
make test
```

For FIFO external command, open a second terminal during run:
```bash
echo "RETURN" > /tmp/external_comms
```

For signal testing:
```bash
# Safe shutdown
Ctrl+C

# Return to base
kill -USR1 $(pgrep auv_swarm)
```

---

## System Calls Used

| Module        | System Calls / APIs                              |
|---------------|--------------------------------------------------|
| main.c        | fork, waitpid, getenv, malloc                    |
| drone.c       | execl, fork, waitpid, sigaction, write, close    |
| mapfile.c     | open, read, write, lseek, close                  |
| fifo.c        | mkfifo, open, read, unlink                       |
| signals.c     | sigaction, kill, write, unlink, _exit            |
| drone.c       | pthread_create, pthread_join, pthread_mutex_*    |
| drone.c       | pthread_cond_wait, pthread_cond_signal           |

---

## Sample Run Output
```
==============================================
  AUV Swarm Simulation — Mother Ship Online
==============================================
[MotherShip] FIFO ready at /tmp/external_comms
[MotherShip] Spawned Drone 0 with PID=12301
[MotherShip] Spawned Drone 1 with PID=12302
[MotherShip] Spawned Drone 2 with PID=12303
[DroneHelper] PID=12310 — Running diagnostics for Drone 0
[DroneHelper] Checking sonar array...  OK
[DroneHelper] Checking propulsion...   OK
[DroneHelper] Checking battery cell... OK
[DroneHelper] Drone 0 is mission-ready.
[Drone 0][Battery] Waiting for sonar to complete...
[Drone 0][Sonar ] Scanned → x=42.3 y=87.1 depth=23.0
[Drone 0][Sonar ] Coordinate sent. Battery thread notified.
[Drone 0][Battery] Sonar confirmed — starting battery drain.
[MotherShip] Received → Drone=0 x=42.3 y=87.1 depth=23.0
[MotherShip] Coord logged to mission.map.

[MotherShip] ── Mission Map ──────────────────
  [01] Drone=0  x=  42.3  y=  87.1  depth=  23.0
  [02] Drone=1  x=  11.0  y=  55.6  depth=  41.2
  [03] Drone=2  x=  73.8  y=  29.4  depth=  10.5
[MotherShip] ── Total: 3 coordinate(s) ──────

[MotherShip] Shutdown complete.
```

---

## Requirements Coverage

| Requirement          | Implemented |
|----------------------|-------------|
| fork + waitpid       | ✅           |
| exec                 | ✅ drone_helper via execl |
| File I/O (all 5)     | ✅ open/read/write/lseek/close |
| pipe                 | ✅ drone → mother coords |
| FIFO                 | ✅ terminal → mother commands |
| pthreads + mutex     | ✅ 3 threads per drone |
| condition variable   | ✅ battery waits on sonar |
| sigaction SIGINT     | ✅ safe shutdown |
| sigaction SIGUSR1    | ✅ return to base |
| Simulated data       | ✅ rand(), sleep() |
| Multi-file + Makefile| ✅           |
