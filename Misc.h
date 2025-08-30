#ifndef __MISC_H__
#define __MISC_H__

#include <thread>
#include <iostream>
#include <deque>
#include <mutex>
#include <condition_variable>
#include <array>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <map>
#include <random>

using namespace std;

enum subsystem
{
    floor_subsystem = 0,
    elevator_subsystem,
    scheduler_subsystem,
    gui_subsystem,
    invalid_subsystem // used for error checking (in case no messages exist)
};

enum button_status
{
    up = 0,
    down = 1,
    idle = 2
};

enum message_type
{
    // Elevator Messages (directed to elevator)
    // Elevator Request
    moveUp = 1,
    moveDown,
    stayIdle,
    dropoffAtFloor,
    departingFloorUp, // when the elevator is leaving a floor
    departingFloorDown,
    switchDirection,

    // Elevator Error Messages (directed to elevator)
    transientFaultOpen,
    transientFaultClose,
    hardFault,

    // Scheduler Messages (directed to scheduler)
    // Scheduler Requests
    arrivedAtFloor, // elevator indiciates to floor it has arrived at the specified floor; scheduler must tell elevator what to do
    reRequestElevator, // scheduler tells floor to rerequest the elevator (elevator reached max capacity)

    // general requests
    terminate_thread,
    terminate_gui,
    any // catch all/invalid
};

typedef struct message
{
    subsystem send_to = invalid_subsystem; // which subsystem is this intended for
    subsystem from = invalid_subsystem;    // where is the message from
    message_type type_message;             // the message type will dictate how the rest of the message if formated
    int time[4] = {0};                     // 0=hh, 1=mm, 2=ss, 3=mmmm
    unsigned short int floor;
    button_status floor_button;
    unsigned short int car_button;
    unsigned short int elevator_num; // elevator number {1, 2, 3}
} message_t;

#define MACHINE_IP_FILE_PATH "machine_ip.txt"

#include "MessageBox/MessageBox.h"
#include "Mailman/Mailman.h"

#endif // #define __MISC_H__