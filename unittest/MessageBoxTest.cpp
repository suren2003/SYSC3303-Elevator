/**
 * This unit testing file will test the MessageBox.cpp
 * file to ensure the functions and its capabilities are
 * working as expected. the "assert.h" library will be used.
 * 
 * @author Karran Dhillon, 101229275
 * @version 1.0 - Project Iter2
 */

#include <assert.h>
#include "../MessageBox/MessageBox.h"

int main(int argc, char ** argv) 
{
    MessageBox msg_box;

    std::cout << "Testing the MessageBox class" << std::endl;
    // Test case 1: Test simple msg put then grab
    message_t msg = {};
    msg.from    = invalid_subsystem;
    msg.send_to = elevator_subsystem;
    msg.type_message = moveUp;
    msg_box.put_message(msg);

    message_t msg_rcv = msg_box.grab_message(elevator_subsystem);
    assert(msg_rcv.from == invalid_subsystem && msg_rcv.send_to == elevator_subsystem);
    std::cout << "test case 1 passed!" << std::endl;

    // Test case 2: test that invalid sender/reciever is rejected
    // Note: invalid msg.from is allowed as its used to signal program termination
    msg.send_to = invalid_subsystem;
    assert(msg_box.put_message(msg) == false);
    std::cout << "test case 2 passed!" << std::endl;

    // Test case 4: test pulling a message from the floor_subsystem queue
    // This also includes testing that values are properly sent
    msg.from = elevator_subsystem;
    msg.send_to = floor_subsystem;
    msg.car_button = 3;
    msg.floor = 3;
    msg_box.put_message(msg);
    msg_rcv = msg_box.grab_message(floor_subsystem);
    assert(msg_rcv.car_button == 3);
    assert(msg_rcv.floor == 3);
    assert(msg.from == elevator_subsystem);
    std::cout << "test case 4 passed!" << std::endl;

    // Test case 5: testing pulling a message from the scheduler_subsystem queue
    msg.from = elevator_subsystem;
    msg.send_to = scheduler_subsystem;
    msg_box.put_message(msg);
    msg_rcv = msg_box.grab_message(scheduler_subsystem);
    assert(msg_rcv.car_button == 3);
    assert(msg_rcv.floor == 3);
    assert(msg.from == elevator_subsystem);
    std::cout << "test case 5 passed!" << std::endl;

    // Test case 6: test that multiple messages, are pulled in order of when they were issued
    message_t msg1;
    msg1.send_to = floor_subsystem;
    msg1.from = elevator_subsystem;
    msg1.floor_button = up;
    msg1.type_message = moveUp;

    message_t msg2;
    msg2.send_to = floor_subsystem;
    msg2.from = scheduler_subsystem;
    msg2.floor_button = down;
    msg2.type_message = moveDown;

    msg_box.put_message(msg1);
    msg_box.put_message(msg2);

    msg_rcv = msg_box.grab_message(floor_subsystem);
    assert(msg_rcv.from == elevator_subsystem && msg_rcv.floor_button == up);
    msg_rcv = msg_box.grab_message(floor_subsystem);
    assert(msg_rcv.from == scheduler_subsystem && msg_rcv.floor_button == down);
    std::cout << "test case 6 passed!" << std::endl;
}