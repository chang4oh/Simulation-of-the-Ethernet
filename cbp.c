/*
Author: Chang Oh
Course: CS 5310
Project: Simulation of the Ethernet
*/

/*
 * Communication Bus Process (CBP)
 * Simulates the shared communication channel in the network
 * Manages frame reception and collision detection
 */

#include "ethernet.h"

/* Global state variables */
BusFrameTracker active_frame;
int station_connections[MAX_STATIONS];
int total_stations = 0;
FILE *bus_log;

/**
 * Resets the frame tracker to empty state
 */
void reset_frame_tracker() {
    active_frame.sender_station = -1;
    active_frame.receiver_station = -1;
    active_frame.current_frame_id = -1;
    active_frame.received_first = 0;
    active_frame.received_second = 0;
}

/**
 * Notifies stations involved in collision
 */
void notify_collision(int *stations, int count) {
    Packet collision_notice;
    collision_notice.message_type = MSG_NOTIFY_COLLISION;
    
    write_log(bus_log, "Collision detected! Informing stations:");
    
    for (int i = 0; i < count; i++) {
        if (stations[i] >= 0 && stations[i] < total_stations) {
            write_log(bus_log, "  Inform Station %d, a collision", stations[i] + 1);
            transmit_packet(station_connections[stations[i]], &collision_notice);
        }
    }
    
    /* Clear the tracker after collision */
    reset_frame_tracker();
}

/**
 * Forwards completed frame to destination
 */
void forward_complete_frame() {
    int dest_index = active_frame.receiver_station - 1;
    
    if (dest_index >= 0 && dest_index < total_stations) {
        write_log(bus_log, "Transfer part 1 of frame %d from Station %d, to Station %d",
                   active_frame.current_frame_id, active_frame.sender_station, 
                   active_frame.receiver_station);
        transmit_packet(station_connections[dest_index], &active_frame.first_segment);
        
        delay_milliseconds(10); /* Brief pause between segments */
        
        write_log(bus_log, "Transfer part 2 of frame %d from Station %d, to Station %d",
                   active_frame.current_frame_id, active_frame.sender_station, 
                   active_frame.receiver_station);
        transmit_packet(station_connections[dest_index], &active_frame.second_segment);
    }
    
    /* Clear tracker after forwarding */
    reset_frame_tracker();
}

/**
 * Handles incoming packet from a station
 */
void handle_incoming_packet(Packet *pkt, int station_index) {
    int collision_parties[2];
    
    if (pkt->message_type == MSG_FIRST_PART) {
        write_log(bus_log, "Receive part 1 of frame %d from Station %d, to Station %d",
                   pkt->frame_id, pkt->source_id, pkt->destination_id);
        
        /* Check collision scenarios */
        if (active_frame.received_first && !active_frame.received_second) {
            /* Collision: new frame before previous completes */
            collision_parties[0] = active_frame.sender_station - 1;
            collision_parties[1] = pkt->source_id - 1;
            notify_collision(collision_parties, 2);
            return;
        } else if (active_frame.received_first && active_frame.received_second) {
            /* Collision: new frame while forwarding */
            collision_parties[0] = active_frame.sender_station - 1;
            collision_parties[1] = pkt->source_id - 1;
            notify_collision(collision_parties, 2);
            return;
        }
        
        /* Store first segment */
        active_frame.sender_station = pkt->source_id;
        active_frame.receiver_station = pkt->destination_id;
        active_frame.current_frame_id = pkt->frame_id;
        active_frame.received_first = 1;
        active_frame.received_second = 0;
        memcpy(&active_frame.first_segment, pkt, sizeof(Packet));
        
    } else if (pkt->message_type == MSG_SECOND_PART) {
        write_log(bus_log, "Receive part 2 of frame %d from Station %d, to Station %d",
                   pkt->frame_id, pkt->source_id, pkt->destination_id);
        
        /* Verify this matches the first segment */
        if (active_frame.received_first && 
            active_frame.sender_station == pkt->source_id &&
            active_frame.current_frame_id == pkt->frame_id) {
            
            active_frame.received_second = 1;
            memcpy(&active_frame.second_segment, pkt, sizeof(Packet));
            
            /* Forward completed frame */
            forward_complete_frame();
        }
    }
}

/**
 * Main entry point for Communication Bus Process
 */
int main(int argc, char *argv[]) {
    int server_sock, max_descriptor;
    fd_set active_sockets;
    struct timeval timeout_val;
    
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <num_stations>\n", argv[0]);
        exit(1);
    }
    
    total_stations = atoi(argv[1]);
    if (total_stations < 2 || total_stations > MAX_STATIONS) {
        fprintf(stderr, "Number of stations must be between 2 and %d\n", MAX_STATIONS);
        exit(1);
    }
    
    /* Open log file for bus activities */
    bus_log = fopen("cbp_log.txt", "w");
    if (!bus_log) {
        perror("Failed to open log file");
        exit(1);
    }
    
    write_log(bus_log, "Communication Bus Process started");
    write_log(bus_log, "Waiting for %d stations to connect...", total_stations);
    
    /* Initialize frame tracker */
    reset_frame_tracker();
    
    /* Initialize connection array */
    for (int i = 0; i < MAX_STATIONS; i++) {
        station_connections[i] = -1;
    }
    
    /* Create listening socket */
    server_sock = setup_server_socket(BUS_PORT);
    if (server_sock < 0) {
        write_log(bus_log, "Failed to create server socket");
        exit(1);
    }
    
    write_log(bus_log, "CBP listening on port %d", BUS_PORT);
    
    /* Accept connections from all stations */
    for (int i = 0; i < total_stations; i++) {
        struct sockaddr_in client_address;
        socklen_t addr_length = sizeof(client_address);
        
        int client_sock = accept(server_sock, (struct sockaddr *)&client_address, &addr_length);
        if (client_sock < 0) {
            perror("Failed to accept connection");
            continue;
        }
        
        /* Receive registration packet */
        Packet registration;
        if (receive_packet(client_sock, &registration) > 0 && registration.message_type == MSG_STATION_REGISTER) {
            int station_num = registration.source_id;
            if (station_num >= 1 && station_num <= total_stations) {
                station_connections[station_num - 1] = client_sock;
                write_log(bus_log, "Station %d connected", station_num);
                
                /* Send acknowledgment */
                Packet ack;
                ack.message_type = MSG_ACKNOWLEDGE;
                transmit_packet(client_sock, &ack);
            }
        }
    }
    
    write_log(bus_log, "All stations connected. Starting simulation...");
    
    /* Main processing loop */
    while (1) {
        FD_ZERO(&active_sockets);
        max_descriptor = -1;
        
        /* Add all station connections to monitoring set */
        for (int i = 0; i < total_stations; i++) {
            if (station_connections[i] >= 0) {
                FD_SET(station_connections[i], &active_sockets);
                if (station_connections[i] > max_descriptor) {
                    max_descriptor = station_connections[i];
                }
            }
        }
        
        /* Configure timeout */
        timeout_val.tv_sec = 1;
        timeout_val.tv_usec = 0;
        
        int activity = select(max_descriptor + 1, &active_sockets, NULL, NULL, &timeout_val);
        
        if (activity < 0) {
            perror("select error");
            break;
        }
        
        /* Check which connections have data */
        for (int i = 0; i < total_stations; i++) {
            if (station_connections[i] >= 0 && FD_ISSET(station_connections[i], &active_sockets)) {
                Packet incoming;
                int result = receive_packet(station_connections[i], &incoming);
                
                if (result > 0) {
                    handle_incoming_packet(&incoming, i);
                } else if (result < 0) {
                    write_log(bus_log, "Station %d disconnected", i + 1);
                    close(station_connections[i]);
                    station_connections[i] = -1;
                }
            }
        }
    }
    
    /* Cleanup resources */
    for (int i = 0; i < total_stations; i++) {
        if (station_connections[i] >= 0) {
            close(station_connections[i]);
        }
    }
    close(server_sock);
    
    write_log(bus_log, "Communication Bus Process terminated");
    fclose(bus_log);
    
    return 0;
}