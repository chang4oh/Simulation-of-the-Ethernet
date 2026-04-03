Author: Chang Oh
Course: CS 5310
Project: Simulation of the Ethernet

## What is this about

3 stations with different frames:

- sent at different times
- sent at same time
- all frames eventually go through

Source code:

- ethernet.h : header file
- utils.c : sockets and logging
- cbp.c : bus program aka simulater
- station.c : station program aka computer

Other files:

- Makefile : compiles all files
- README.md : instruction on compile and testing program
- description.txt : describes implementation
- station1_input.txt, station2_input.txt, station3_input.txt : test data
- station1_log.txt, station2_log.txt, station3_log.txt, cbp_log.txt : log data (created after execution)

## Compiile and Run

I added cleanall and killall command because
after running makefile, I run into problem:
You will get this after "make" command after initial command
gcc -Wall -g -std=c99 -c cbp.c
gcc -Wall -g -std=c99 -c utils.c
gcc -Wall -g -std=c99 -o cbp cbp.o utils.o -lm
/usr/bin/ld: cannot open output file cbp: Text file busy
collect2: error: ld returned 1 exit status
make: \*\*\* [Makefile:21: cbp] Error 1

Cleanout any file handles:
make cleanall

Terminates all processes:
killall cbp station

Compile:
make
You will get this after "make" command
gcc -Wall -g -std=c99 -c cbp.c
gcc -Wall -g -std=c99 -c utils.c
gcc -Wall -g -std=c99 -o cbp cbp.o utils.o -lm
gcc -Wall -g -std=c99 -c station.c
gcc -Wall -g -std=c99 -o station station.o utils.o -lm

Run the bus:
./cbp 3

Run the stations (in different terminals):
./station 1 127.0.0.1 // station1_log.txt created
./station 2 127.0.0.1 // station2_log.txt created
./station 3 127.0.0.1 // station3_log.txt created

Check the results:
You will get this after "cat cbp_log.txt" command
[16:47:20] Communication Bus Process started
[16:47:20] Waiting for 3 stations to connect...
[16:47:20] CBP listening on port 8000

You will get this after "cat station1_log.txt" command
[16:52:32] Station 1 started
[16:52:32] Reading input from: station1_input.txt  
[16:52:32] Connecting to CBP at 127.0.0.1:8000
[16:52:32] Successfully registered with CBP
[16:52:33] Starting frame transmission...
[16:52:33] Processing: Frame 1
[16:52:33] Send part 1 of frame 1 to Station 3
[16:52:33] Send part 2 of frame 1 to Station 3
[16:52:33] Frame 1 successfully sent to Station 3  
[16:52:33] Processing: Frame 2
[16:52:33] Send part 1 of frame 2 to Station 2
[16:52:33] Send part 2 of frame 2 to Station 2
[16:52:34] Frame 2 successfully sent to Station 2  
[16:52:34] Processing: Frame 3
[16:52:34] Send part 1 of frame 3 to Station 3
[16:52:34] Send part 2 of frame 3 to Station 3
[16:52:34] Frame 3 successfully sent to Station 3  
[16:52:34] Processing: Frame 4
[16:52:34] Send part 1 of frame 4 to Station 2
[16:52:34] Send part 2 of frame 4 to Station 2
[16:52:34] Frame 4 successfully sent to Station 2  
[16:52:34] All frames processed. Station 1 terminating.

You will get this after "cat station2_log.txt" command
[16:54:17] Station 2 started
[16:54:17] Reading input from: station2_input.txt  
[16:54:17] Connecting to CBP at 127.0.0.1:8000
[16:54:17] Successfully registered with CBP
[16:54:18] Starting frame transmission...
[16:54:18] Processing: Frame 1
[16:54:18] Send part 1 of frame 1 to Station 1
[16:54:18] Send part 2 of frame 1 to Station 1
[16:54:18] Frame 1 successfully sent to Station 1  
[16:54:18] Processing: Frame 2
[16:54:18] Send part 1 of frame 2 to Station 3
[16:54:18] Send part 2 of frame 2 to Station 3
[16:54:19] Frame 2 successfully sent to Station 3  
[16:54:19] Processing: Frame 3
[16:54:19] Send part 1 of frame 3 to Station 1
[16:54:19] Send part 2 of frame 3 to Station 1
[16:54:19] Frame 3 successfully sent to Station 1  
[16:54:19] All frames processed. Station 2 terminating.

You will get this after "cat station3_log.txt" command
[16:54:28] Station 3 started
[16:54:28] Reading input from: station3_input.txt  
[16:54:28] Connecting to CBP at 127.0.0.1:8000
[16:54:28] Successfully registered with CBP
[16:54:29] Starting frame transmission...
[16:54:29] Processing: Frame 1
[16:54:29] Send part 1 of frame 1 to Station 2
[16:54:29] Send part 2 of frame 1 to Station 2
