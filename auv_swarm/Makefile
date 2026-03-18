CC      = gcc
CFLAGS  = -Wall -Wextra -Wpedantic -Iinclude
LIBS    = -lpthread
SRCS    = src/main.c src/drone.c src/utils.c \
          src/fifo.c src/mapfile.c src/signals.c
TARGET  = auv_swarm
HELPER  = drone_helper

.PHONY: all clean run test

all: $(TARGET) $(HELPER)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS) $(LIBS)

$(HELPER): src/drone_helper.c
	$(CC) $(CFLAGS) -o $(HELPER) src/drone_helper.c

# Normal simulation run
run: all
	./$(TARGET)

# Stress test — spawns 6 drones instead of 3
test: all
	@echo "=== STRESS TEST: 6 drones ==="
	AUV_NUM_DRONES=6 ./$(TARGET)

clean:
	rm -f $(TARGET) $(HELPER) logs/mission.map
	rm -f /tmp/external_comms
