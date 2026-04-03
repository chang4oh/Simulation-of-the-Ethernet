/*
Author: Chang Oh
Course: CS 5310
Project: Simulation of the Ethernet
*/

#include "ethernet.h"
#include <stdarg.h>

/**
 * Pauses execution for specified milliseconds
 * Using select for better timing precision than sleep
 */
void delay_milliseconds(int ms) {
    struct timeval timeout;
    timeout.tv_sec = ms / 1000;
    timeout.tv_usec = (ms % 1000) * 1000;
    select(0, NULL, NULL, NULL, &timeout);
}

/**
 * Sets up a server socket that listens for incoming connections
 * Returns socket descriptor or -1 if setup fails
 */
int setup_server_socket(int port) {
    int sock_descriptor;
    struct sockaddr_in server_address;
    int reuse_option = 1;
    
    /* Initialize socket */
    sock_descriptor = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_descriptor < 0) {
        perror("Socket creation failed");
        return -1;
    }
    
    /* Allow quick restart by reusing the address */
    if (setsockopt(sock_descriptor, SOL_SOCKET, SO_REUSEADDR, &reuse_option, sizeof(reuse_option)) < 0) {
        perror("Socket option setup failed");
        close(sock_descriptor);
        return -1;
    }
    
    /* Configure server address */
    memset(&server_address, 0, sizeof(server_address));
    server_address.sin_family = AF_INET;
    server_address.sin_addr.s_addr = INADDR_ANY;
    server_address.sin_port = htons(port);
    
    /* Bind socket to the specified port */
    if (bind(sock_descriptor, (struct sockaddr *)&server_address, sizeof(server_address)) < 0) {
        perror("Binding failed");
        close(sock_descriptor);
        return -1;
    }
    
    /* Start listening for connections */
    if (listen(sock_descriptor, MAX_STATIONS) < 0) {
        perror("Listen failed");
        close(sock_descriptor);
        return -1;
    }
    
    return sock_descriptor;
}

/**
 * Establishes connection to a remote server
 * Returns socket descriptor or -1 on failure
 */
int connect_to_bus(const char *host, int port) {
    int sock_descriptor;
    struct sockaddr_in server_address;
    
    /* Create socket for connection */
    sock_descriptor = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_descriptor < 0) {
        perror("Socket creation failed");
        return -1;
    }
    
    /* Prepare server address structure */
    memset(&server_address, 0, sizeof(server_address));
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(port);
    
    /* Convert IP address string to binary */
    if (inet_pton(AF_INET, host, &server_address.sin_addr) <= 0) {
        perror("Invalid IP address");
        close(sock_descriptor);
        return -1;
    }
    
    /* Attempt connection to server */
    if (connect(sock_descriptor, (struct sockaddr *)&server_address, sizeof(server_address)) < 0) {
        perror("Connection failed");
        close(sock_descriptor);
        return -1;
    }
    
    return sock_descriptor;
}

/**
 * Sends a packet through the network socket
 */
void transmit_packet(int socket_fd, Packet *pkt) {
    int bytes_sent = send(socket_fd, pkt, sizeof(Packet), 0);
    if (bytes_sent < 0) {
        perror("Packet transmission failed");
    }
}

/**
 * Receives a packet from the network socket
 * Returns 1 on success, 0 on timeout, -1 on error
 */
int receive_packet(int socket_fd, Packet *pkt) {
    int bytes_received = recv(socket_fd, pkt, sizeof(Packet), 0);
    if (bytes_received < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return 0; /* Timeout occurred */
        }
        perror("Packet reception failed");
        return -1;
    } else if (bytes_received == 0) {
        return -1; /* Connection closed by peer */
    }
    return 1;
}

/**
 * Writes formatted log entry with timestamp
 */
void write_log(FILE *log, const char *format, ...) {
    time_t current_time;
    struct tm *time_info;
    char time_string[64];
    va_list arguments;
    
    /* Get current timestamp */
    time(&current_time);
    time_info = localtime(&current_time);
    strftime(time_string, sizeof(time_string), "%H:%M:%S", time_info);
    
    /* Write timestamp prefix */
    fprintf(log, "[%s] ", time_string);
    
    /* Write formatted message */
    va_start(arguments, format);
    vfprintf(log, format, arguments);
    va_end(arguments);
    
    fprintf(log, "\n");
    fflush(log);
}