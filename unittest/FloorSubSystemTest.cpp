/**
 * This unit testing file will test the FloorSubSystem.cpp
 * file to ensure the functions and its capabilities are
 * working as expected. the "assert.h" library will be used.
 * 
 * @author Connor Quinlan 101236956, Abdullah Baseem 101220723, Suren Kulasegaram 101220595
 * @version 1.0 - Project Iter5
 */

#include <assert.h>
#include <chrono>
#include "../MessageBox/MessageBox.h"
#include "../Misc.h"
#include "../FloorSubSystem/FloorSubSystem.h"

// static variable initilization
in_addr_t InetAddress::elevatorHost  = inet_addr("127.0.0.1");
in_addr_t InetAddress::schedulerHost = inet_addr("127.0.0.1");
in_addr_t InetAddress::guiHost       = inet_addr("127.0.0.1");
in_addr_t InetAddress::floorHost     = inet_addr("127.0.0.1");

int main(int argc, char ** argv)
{
    MessageBox msg_box;

    FloorSubSystem floor(msg_box);

    std::cout << "Testing the FloorSubSystem class" << std::endl;

    std::map<int, std::vector<message_t>> messages = floor.loadMessagesFromCSV("test.csv"); // Load all messages from CSV

    std::thread floor_thread([&floor, &messages]() {
        floor("Floor 1", messages[1]);
    });

    // Grab message from floor, floor should be waiting
    message_t msg = msg_box.grab_message(scheduler_subsystem);
    assert(msg.from == floor_subsystem);
    assert(msg.type_message == moveUp || msg.type_message == moveDown);
    std::cout << "[Test] Scheduler received request from Floor" << std::endl;

    // Send dummy to make re request
    msg.from = scheduler_subsystem;
    msg.send_to = floor_subsystem;
    msg.type_message = reRequestElevator;
    msg_box.put_message(msg);

    // Grab the re request message
    msg = msg_box.grab_message(scheduler_subsystem);
    assert(msg.from == floor_subsystem);
    assert(msg.type_message == moveUp || msg.type_message == moveDown);
    std::cout << "[Test] Scheduler received request from Floor" << std::endl;

    // Send dummy confirmation for pickup (can send same message back for testing)
    msg.from = scheduler_subsystem;
    msg.send_to = floor_subsystem;
    msg_box.put_message(msg);

    // Grab message from floor to elevator, this one will have a transient fault
    msg = msg_box.grab_message(elevator_subsystem); 
    assert(msg.from == floor_subsystem);
    assert(msg.type_message == transientFaultClose);
    std::cout << "[Test] Elevator received Error Message from Floor" << std::endl;

    msg = msg_box.grab_message(scheduler_subsystem);
    assert(msg.from == floor_subsystem);
    assert(msg.type_message == moveUp);
    std::cout << "[Test] Scheduler received request from Floor" << std::endl;

    // Send dummy confirmation for pickup (can send same message back for testing)
    msg.from = scheduler_subsystem;
    msg.send_to = floor_subsystem;
    msg_box.put_message(msg);

    // Join the thread
    floor_thread.join();
    std::cout << "[Test] Tests Passed!" << std::endl;
    return 0;
}
