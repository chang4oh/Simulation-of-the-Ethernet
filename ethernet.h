/*
Author: Chang Oh
Course: CS 5310
Project: Simulation of the Ethernet
*/

#ifndef ETHERNET_H
#define ETHERNET_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/select.h>

/* Simulation configuration constants */
#define MAX_STATIONS 10
#define SLOT_DURATION_MS 100  /* How long each time slot lasts */
#define MAX_RETRY_ATTEMPTS 16
#define BACKOFF_TRANSITION 10
#define MAX_BUFFER 1024
#define BUS_PORT 8000  /* Port where the bus waits for connections */

/* Different message types in the network */
#define MSG_FIRST_PART 1
#define MSG_SECOND_PART 2
#define MSG_NOTIFY_COLLISION 3
#define MSG_STATION_REGISTER 4
#define MSG_ACKNOWLEDGE 5

/* Packet structure for network communication */
typedef struct {
    int message_type;       /* Type identifier for this packet */
    int source_id;          /* Sender's station number */
    int destination_id;     /* Receiver's station number */
    int frame_id;           /* Frame identifier */
    int segment_num;        /* Which segment (1 or 2) */
    char payload[256];      /* Additional data space */
} Packet;

/* Bus's internal frame tracking structure */
typedef struct {
    int sender_station;
    int receiver_station;
    int current_frame_id;
    int received_first;     /* Flag: got first segment? */
    int received_second;    /* Flag: got second segment? */
    Packet first_segment;
    Packet second_segment;
} BusFrameTracker;

/* Utility function declarations */
void delay_milliseconds(int ms);
int setup_server_socket(int port);
int connect_to_bus(const char *host, int port);
void transmit_packet(int socket_fd, Packet *pkt);
int receive_packet(int socket_fd, Packet *pkt);
void write_log(FILE *log, const char *format, ...);

#endif /* ETHERNET_H */