# Author: Chang Oh
# Course: CS 5310
# Project: Simulation of the Ethernet
# Makefile

CC = gcc
CFLAGS = -Wall -g -std=c99
LDFLAGS = -lm

# Object files
UTILS_OBJ = utils.o
CBP_OBJ = cbp.o
STATION_OBJ = station.o

# Executables
CBP_EXEC = cbp
STATION_EXEC = station

# Default target
all: $(CBP_EXEC) $(STATION_EXEC)

# Communication Bus Process executable
$(CBP_EXEC): $(CBP_OBJ) $(UTILS_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Station Process executable
$(STATION_EXEC): $(STATION_OBJ) $(UTILS_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Object files
utils.o: utils.c ethernet.h
	$(CC) $(CFLAGS) -c utils.c

cbp.o: cbp.c ethernet.h
	$(CC) $(CFLAGS) -c cbp.c

station.o: station.c ethernet.h
	$(CC) $(CFLAGS) -c station.c

# Clean up build files
clean:
	rm -f *.o $(CBP_EXEC) $(STATION_EXEC)

# Clean up all generated files including logs
cleanall: clean
	rm -f *_log.txt

# Help target
help:
	@echo "Available targets:"
	@echo "  all          - Build both CBP and Station executables (default)"
	@echo "  cbp          - Build Communication Bus Process only"
	@echo "  station      - Build Station Process only"
	@echo "  clean        - Remove object files and executables"
	@echo "  cleanall     - Remove all generated files including logs"
	@echo "  help         - Show this help message"

.PHONY: all clean cleanall sample-input help