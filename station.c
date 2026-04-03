/*
Author: Chang Oh
Course: CS 5310
Project: Simulation of the Ethernet
*/

/*
 * Station Process
 * Represents a computer node on the Ethernet
 * Handles frame transmission using CSMA/CD with exponential backoff
 */

#include "ethernet.h"

/* Station state variables */
int my_station_id;
int bus_connection;
FILE *activity_log;
FILE *input_data;
volatile int got_collision = 0;

/**
 * Placeholder signal handler (not currently used)
 */
void signal_handler(int sig) {
    /* Reserved for future use */
}

/**
 * Checks if bus sent collision notification
 * timeout: how many milliseconds to wait
 * Returns 1 if collision occurred, 0 otherwise
 */
int check_collision_status(int timeout) {
    fd_set read_set;
    struct timeval wait_time;
    Packet incoming;
    
    FD_ZERO(&read_set);
    FD_SET(bus_connection, &read_set);
    
    wait_time.tv_sec = timeout / 1000;
    wait_time.tv_usec = (timeout % 1000) * 1000;
    
    int status = select(bus_connection + 1, &read_set, NULL, NULL, &wait_time);
    
    if (status > 0 && FD_ISSET(bus_connection, &read_set)) {
        if (receive_packet(bus_connection, &incoming) > 0) {
            if (incoming.message_type == MSG_NOTIFY_COLLISION) {
                got_collision = 1;
                return 1;
            }
        }
    }
    
    return 0;
}

/**
 * Computes wait time using Binary Exponential Backoff
 * retries: number of collision attempts so far
 * Returns: random number of time slots to wait
 */
int compute_backoff_delay(int retries) {
    int slot_limit;
    
    /* Calculate maximum based on retry count */
    if (retries <= BACKOFF_TRANSITION) {
        slot_limit = (1 << retries) - 1; /* 2^retries - 1 */
    } else {
        slot_limit = 1023; /* Cap at 1023 after transition point */
    }
    
    /* Random selection within range */
    return rand() % (slot_limit + 1);
}

/**
 * Attempts to send a frame to destination
 * frame_id: identifier for this frame
 * target: destination station number
 * Returns: 1 if successful, 0 if failed after max retries
 */
int transmit_frame(int frame_id, int target) {
    Packet packet;
    int retry_count = 0;
    int wait_slots;
    
    while (retry_count < MAX_RETRY_ATTEMPTS) {
        got_collision = 0;
        
        /* Build and send first segment */
        packet.message_type = MSG_FIRST_PART;
        packet.source_id = my_station_id;
        packet.destination_id = target;
        packet.frame_id = frame_id;
        packet.segment_num = 1;
        sprintf(packet.payload, "Frame %d, Segment 1", frame_id);
        
        write_log(activity_log, "Send part 1 of frame %d to Station %d", 
                   frame_id, target);
        transmit_packet(bus_connection, &packet);
        
        /* Check for collision during transmission */
        if (check_collision_status(SLOT_DURATION_MS / 2)) {
            retry_count++;
            write_log(activity_log, "A collision informed (during part 1 transmission)");
            
            if (retry_count >= MAX_RETRY_ATTEMPTS) {
                write_log(activity_log, "Frame %d failed after %d collisions", 
                           frame_id, MAX_RETRY_ATTEMPTS);
                return 0;
            }
            
            /* Apply backoff algorithm */
            wait_slots = compute_backoff_delay(retry_count);
            write_log(activity_log, "Wait for %d time slot(s) before retransmission", 
                       wait_slots);
            
            delay_milliseconds(wait_slots * SLOT_DURATION_MS);
            continue; /* Try again from segment 1 */
        }
        
        /* Send second segment */
        packet.message_type = MSG_SECOND_PART;
        packet.segment_num = 2;
        sprintf(packet.payload, "Frame %d, Segment 2", frame_id);
        
        write_log(activity_log, "Send part 2 of frame %d to Station %d", 
                   frame_id, target);
        transmit_packet(bus_connection, &packet);
        
        /* Wait one slot to confirm successful transmission */
        if (check_collision_status(SLOT_DURATION_MS)) {
            retry_count++;
            write_log(activity_log, "A collision informed (during uncertain period)");
            
            if (retry_count >= MAX_RETRY_ATTEMPTS) {
                write_log(activity_log, "Frame %d failed after %d collisions", 
                           frame_id, MAX_RETRY_ATTEMPTS);
                return 0;
            }
            
            /* Apply backoff and retry */
            wait_slots = compute_backoff_delay(retry_count);
            write_log(activity_log, "Wait for %d time slot(s) before retransmission", 
                       wait_slots);
            
            delay_milliseconds(wait_slots * SLOT_DURATION_MS);
            continue;
        }
        
        /* Success */
        write_log(activity_log, "Frame %d successfully sent to Station %d", 
                   frame_id, target);
        return 1;
    }
    
    write_log(activity_log, "Frame %d suspended after %d collisions", 
               frame_id, MAX_RETRY_ATTEMPTS);
    return 0;
}

/**
 * Extracts destination from input line
 * line: input string to parse
 * destination: pointer to store result
 * Returns: 1 on success, 0 on failure
 */
int parse_destination(char *line, int *destination) {
    char *segment;
    
    /* Format: "Frame X, To Station Y" */
    segment = strtok(line, ",");
    if (!segment) return 0;
    
    segment = strtok(NULL, ",");
    if (!segment) return 0;
    
    /* Extract station number */
    if (sscanf(segment, " To Station %d", destination) == 1) {
        return 1;
    }
    
    return 0;
}

/**
 * Main entry point for Station Process
 */
int main(int argc, char *argv[]) {
    char log_filename[64];
    char input_filename[64];
    char line[256];
    int current_frame = 1;
    int target_station;
    
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <station_id> <bus_hostname>\n", argv[0]);
        exit(1);
    }
    
    my_station_id = atoi(argv[1]);
    const char *bus_hostname = argv[2];
    
    /* Initialize random seed */
    srand(time(NULL) + my_station_id);
    
    /* Open activity log */
    sprintf(log_filename, "station%d_log.txt", my_station_id);
    activity_log = fopen(log_filename, "w");
    if (!activity_log) {
        perror("Failed to open log file");
        exit(1);
    }
    
    write_log(activity_log, "Station %d started", my_station_id);
    
    /* Open input data file */
    sprintf(input_filename, "station%d_input.txt", my_station_id);
    input_data = fopen(input_filename, "r");
    if (!input_data) {
        write_log(activity_log, "Failed to open input file: %s", input_filename);
        fprintf(stderr, "Failed to open input file: %s\n", input_filename);
        fclose(activity_log);
        exit(1);
    }
    
    write_log(activity_log, "Reading input from: %s", input_filename);
    
    /* Connect to bus */
    write_log(activity_log, "Connecting to bus at %s:%d", bus_hostname, BUS_PORT);
    bus_connection = connect_to_bus(bus_hostname, BUS_PORT);
    if (bus_connection < 0) {
        write_log(activity_log, "Failed to connect to bus");
        fclose(activity_log);
        fclose(input_data);
        exit(1);
    }
    
    /* Register with bus */
    Packet registration;
    registration.message_type = MSG_STATION_REGISTER;
    registration.source_id = my_station_id;
    transmit_packet(bus_connection, &registration);
    
    /* Wait for acknowledgment */
    Packet ack;
    if (receive_packet(bus_connection, &ack) > 0 && ack.message_type == MSG_ACKNOWLEDGE) {
        write_log(activity_log, "Successfully registered with bus");
    }
    
    /* Small delay for synchronization */
    delay_milliseconds(1000);
    
    write_log(activity_log, "Starting frame transmission...");
    
    /* Process input file */
    while (fgets(line, sizeof(line), input_data)) {
        /* Remove newline */
        line[strcspn(line, "\n")] = 0;
        
        /* Skip empty lines */
        if (strlen(line) == 0) continue;
        
        /* Parse line */
        if (parse_destination(line, &target_station)) {
            write_log(activity_log, "Processing: %s", line);
            
            /* Transmit the frame */
            transmit_frame(current_frame, target_station);
            current_frame++;
            
            /* Brief delay between frames */
            delay_milliseconds(SLOT_DURATION_MS);
        } else {
            write_log(activity_log, "Invalid input line: %s", line);
        }
    }
    
    write_log(activity_log, "All frames processed. Station %d terminating.", my_station_id);
    
    /* Cleanup */
    close(bus_connection);
    fclose(input_data);
    fclose(activity_log);
    
    return 0;
}