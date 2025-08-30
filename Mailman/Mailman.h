/**
 * Header file for the mailman class.
 * 
 * This is responsible for sending and receiving aynchronous messages
 * to/from UDP clients. It is modelled similar to the WorkQueue example
 * done in class.
 * 
 * @author Karran Dhillon 101229275
 * @version 1.0 - Project Iter3
*/

#ifndef __MAILMAN_H__
#define __MAILMAN_H__

#include "../Datagram.h"
#include "../Misc.h"
#include <vector>

// port definitions for network I/O sockets
#define PORT_BASE_OFFSET   (5000)
// scheduler ports
#define SCHEDULER_W_FLOOR_PORT     (PORT_BASE_OFFSET + 0) // interfacing to floor subsystem
#define SCHEDULER_W_ELEVATOR_PORT  (PORT_BASE_OFFSET + 1) // interfacing to scheduler subsystem
// floor ports
#define BASE_FLOOR_PORT    (SCHEDULER_W_ELEVATOR_PORT + 1)

// kept here as visualization
// #define FLOOR_1_PORT       (SCHEDULER_W_ELEVATOR_PORT + 1)
// #define FLOOR_2_PORT       (SCHEDULER_W_ELEVATOR_PORT + 2)
// #define FLOOR_3_PORT       (SCHEDULER_W_ELEVATOR_PORT + 3)
// #define FLOOR_4_PORT       (SCHEDULER_W_ELEVATOR_PORT + 4)
// #define FLOOR_5_PORT       (SCHEDULER_W_ELEVATOR_PORT + 5)
// #define FLOOR_6_PORT       (SCHEDULER_W_ELEVATOR_PORT + 6)
// #define FLOOR_7_PORT       (SCHEDULER_W_ELEVATOR_PORT + 7)
// #define FLOOR_8_PORT       (SCHEDULER_W_ELEVATOR_PORT + 8)
// #define FLOOR_9_PORT       (SCHEDULER_W_ELEVATOR_PORT + 9)
// #define FLOOR_10_PORT      (SCHEDULER_W_ELEVATOR_PORT + 10)
// #define FLOOR_11_PORT      (SCHEDULER_W_ELEVATOR_PORT + 11)
// #define FLOOR_12_PORT      (SCHEDULER_W_ELEVATOR_PORT + 12)
// #define FLOOR_13_PORT      (SCHEDULER_W_ELEVATOR_PORT + 13)
// #define FLOOR_14_PORT      (SCHEDULER_W_ELEVATOR_PORT + 14)
// #define FLOOR_15_PORT      (SCHEDULER_W_ELEVATOR_PORT + 15)
// #define FLOOR_16_PORT      (SCHEDULER_W_ELEVATOR_PORT + 16)
// #define FLOOR_17_PORT      (SCHEDULER_W_ELEVATOR_PORT + 17)
// #define FLOOR_18_PORT      (SCHEDULER_W_ELEVATOR_PORT + 18)
// #define FLOOR_19_PORT      (SCHEDULER_W_ELEVATOR_PORT + 19)
// #define FLOOR_20_PORT      (SCHEDULER_W_ELEVATOR_PORT + 20)
// #define FLOOR_21_PORT      (SCHEDULER_W_ELEVATOR_PORT + 21)
// #define FLOOR_22_PORT      (SCHEDULER_W_ELEVATOR_PORT + 22)
// elevator ports
#define BASE_ELEVATOR_PORT (BASE_FLOOR_PORT + 23) // use as a base for offsetting to correct elevator
#define ELEVATOR_1_PORT    (BASE_FLOOR_PORT + 23)
#define ELEVATOR_2_PORT    (BASE_FLOOR_PORT + 24)
#define ELEVATOR_3_PORT    (BASE_FLOOR_PORT + 25)
#define ELEVATOR_4_PORT    (BASE_FLOOR_PORT + 26)
#define GUI_PORT           (BASE_FLOOR_PORT + 27)

// forward decleration
class MessageBox;

class Mailman
{
public:
    Mailman(in_port_t port, MessageBox& msg_box, subsystem sub) : message_box(msg_box), 
                                                                        receiveSocket(port),
                                                                        subSystem(sub)
                                                                        {};

private:
    in_port_t port;
    MessageBox& message_box;
    DatagramSocket receiveSocket;
    subsystem subSystem;

public:
    void startReceive(); // thread to handle incoming messages
    void startSend();    // thread to handle outgoing messages

// made public for testing purposes
public:
    message_t convertToMessage(DatagramPacket &packet) const; // convert an array of bytes to a message_t struct
    void      convertToPacket(message_t &msg_struct, DatagramPacket &pkt) const; // convert a message_t struct to an array of bytes
};

#endif // #define __MAILMAN_H__