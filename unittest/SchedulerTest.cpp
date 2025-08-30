/**
 * This unit testing file will test the Scheduler.cpp
 * file to ensure the functions and its capabilities are
 * working as expected. the "assert.h" library will be used.
 * 
 * @author George Papoutsis 101235880, Connor Quinlan 101236956
 * @version 1.0 - Project Iter5
 */

#include <assert.h>
#include <chrono>
#include <iostream>
#include "../MessageBox/MessageBox.h"
#include "../Misc.h"
#include "../Scheduler/Scheduler.h"

// static variable initilization
in_addr_t InetAddress::elevatorHost  = inet_addr("127.0.0.1");
in_addr_t InetAddress::schedulerHost = inet_addr("127.0.0.1");
in_addr_t InetAddress::guiHost       = inet_addr("127.0.0.1");
in_addr_t InetAddress::floorHost     = inet_addr("127.0.0.1");

using namespace Scheduler;

int main() 
{
    MessageBox messageBox;

    Scheduler::SchedulerContext scheduler(messageBox);

    std::thread scheduler_thread(std::ref(scheduler), "SchedulerTest");

    // Allow the thread some time to start
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    std::cout << "Testing the Scheduler class" << std::endl;

    // First Test case
    message_t test_msg;
    test_msg.from = floor_subsystem;
    test_msg.send_to = scheduler_subsystem;
    test_msg.floor = 2;
    test_msg.car_button = 6;
    test_msg.floor_button = up;
    test_msg.type_message = moveUp;
    messageBox.put_message(test_msg);
    message_t rcv_msg = messageBox.grab_message(elevator_subsystem);
    assert(rcv_msg.send_to == elevator_subsystem && rcv_msg.from == scheduler_subsystem && rcv_msg.type_message == moveUp);
    std::cout << "Test case 1 passed!" << std::endl;

    // Move the state of the Scheduler
    message_t update_msg;
    update_msg.from = elevator_subsystem;
    update_msg.send_to = scheduler_subsystem;
    update_msg.elevator_num = 1;
    update_msg.floor = 1;
    update_msg.type_message = departingFloorUp;
    messageBox.put_message(update_msg);
    
    // Second test case
    message_t response_msg;
    response_msg.from = elevator_subsystem;
    response_msg.send_to = scheduler_subsystem;
    response_msg.elevator_num = 1;
    response_msg.floor = 2;
    response_msg.type_message = arrivedAtFloor;
    messageBox.put_message(response_msg);
    message_t elevator_msg = messageBox.grab_message(elevator_subsystem);
    assert(elevator_msg.from == scheduler_subsystem && elevator_msg.send_to == elevator_subsystem && elevator_msg.type_message == dropoffAtFloor);
    std::cout << "Test case 2 passed!" << std::endl;

    // Move the state of the Scheduler
    update_msg.from = elevator_subsystem;
    update_msg.send_to = scheduler_subsystem;
    update_msg.elevator_num = 1;
    update_msg.floor = 2;
    update_msg.type_message = departingFloorUp;
    messageBox.put_message(update_msg);

    // Move the state of the Scheduler
    update_msg.from = elevator_subsystem;
    update_msg.send_to = scheduler_subsystem;
    update_msg.elevator_num = 1;
    update_msg.floor = 6;
    update_msg.type_message = arrivedAtFloor;
    messageBox.put_message(update_msg);

    // Third test case
    message_t capacity_test_msg;
    capacity_test_msg.from = floor_subsystem;
    capacity_test_msg.send_to = scheduler_subsystem;
    capacity_test_msg.floor = 2;
    capacity_test_msg.car_button = 3;
    capacity_test_msg.floor_button = up;
    capacity_test_msg.type_message = moveUp;
    for (int i = 0; i < 13; i++) { messageBox.put_message(capacity_test_msg); }
    message_t capacity_test_rcv = messageBox.grab_message(floor_subsystem);
    capacity_test_rcv = messageBox.grab_message(floor_subsystem);
    assert(capacity_test_rcv.from == scheduler_subsystem && capacity_test_rcv.type_message == reRequestElevator);
    std::cout << "Test case 3 passed!" << std::endl;

    // Adjust Elevator states
    update_msg.from = elevator_subsystem;
    update_msg.send_to = scheduler_subsystem;
    update_msg.floor = 1;
    update_msg.type_message = departingFloorUp;
    for (int a = 1; a < 5; a++) {
        update_msg.elevator_num = a;
        messageBox.put_message(update_msg);
    }
    update_msg.floor = 2;
    update_msg.type_message = arrivedAtFloor;
    for (int b = 1; b < 5; b++) {
        update_msg.elevator_num = b;
        messageBox.put_message(update_msg);
    }
    update_msg.floor = 2;
    update_msg.type_message = departingFloorUp;
    for (int a = 1; a < 5; a++) {
        update_msg.elevator_num = a;
        messageBox.put_message(update_msg);
    }
    update_msg.floor = 3;
    update_msg.type_message = arrivedAtFloor;
    for (int b = 1; b < 5; b++) {
        update_msg.elevator_num = b;
        messageBox.put_message(update_msg);
    }

    // Fourth test case
    message_t final_msg;
    final_msg.from = floor_subsystem;
    final_msg.send_to = scheduler_subsystem;
    final_msg.type_message = terminate_thread;
    messageBox.put_message(final_msg);
    message_t msg = messageBox.grab_message(elevator_subsystem);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    assert(msg.from == scheduler_subsystem && msg.send_to == elevator_subsystem && scheduler_thread.joinable());
    std::cout << "Test case 4 passed!" << std::endl;

    // Join the thread
    scheduler_thread.join();

    std::cout << "All test cases passed!" << std::endl;

    return 0;
}