/**
 * This unit testing file will test the ElevatorSubSystem.cpp
 * file to ensure the functions and its capabilities are
 * working as expected. The "assert.h" library will be used.
 * ElevatorSubSystem outputs each message it receives so we'll
 * send a message and capture the output to ensure it is same as
 * the message we sent
 * 
 * @author Suren Kulasegaram, 101220595; Abdullah Baseem, 101220723
 * @version 1.0 - Project Iter3
 */


#include "../MessageBox/MessageBox.h"
#include "../ElevatorSubSystem/ElevatorSubSystem.h"
#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <assert.h>

// static variable initilization
in_addr_t InetAddress::elevatorHost  = inet_addr("127.0.0.1");
in_addr_t InetAddress::schedulerHost = inet_addr("127.0.0.1");
in_addr_t InetAddress::guiHost       = inet_addr("127.0.0.1");
in_addr_t InetAddress::floorHost     = inet_addr("127.0.0.1");

using namespace ElevatorSubSystem;
 
int main() {
    MessageBox messageBox;

    ElevatorSubSystemContext elevator(messageBox, 1);

    std::cout << "Elevator Unit Test starting..." << std::endl << "Takes a while..." << std::endl;

    // Redirect std::cout to capture output
    std::ostringstream buffer;
    std::streambuf* oldCout = std::cout.rdbuf(buffer.rdbuf());

    std::thread elevatorThread(std::ref(elevator), "ElevatorTest");

    // Allow the thread some time to start
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // Elevator will be idle, first start with going up
    message_t test_msg;
    test_msg.from = scheduler_subsystem;
    test_msg.send_to = elevator_subsystem;
    test_msg.floor = 2;
    test_msg.floor_button = up;
    test_msg.type_message = moveUp;
    messageBox.put_message(test_msg);

    // From floor 2, drop off to floor 3
    test_msg.from = scheduler_subsystem;
    test_msg.send_to = elevator_subsystem;
    test_msg.floor = 2;
    test_msg.car_button = 3;
    test_msg.type_message = dropoffAtFloor;
    messageBox.put_message(test_msg);

    // Will be 4 messages: departingFloor 1, arriveAtFloor 2, departingFloor 2, arriveAtFloor 3
    messageBox.grab_message(scheduler_subsystem);
    messageBox.grab_message(scheduler_subsystem);
    messageBox.grab_message(scheduler_subsystem);
    messageBox.grab_message(scheduler_subsystem);

    // Now: we are at floor 3: floor 1 requests to go up
    test_msg.from = scheduler_subsystem;
    test_msg.send_to = elevator_subsystem;
    test_msg.floor = 1;
    test_msg.type_message = moveUp;
    messageBox.put_message(test_msg);

    // At the same time: floor 2 requests to go up
    test_msg.from = scheduler_subsystem;
    test_msg.send_to = elevator_subsystem;
    test_msg.floor = 2;
    test_msg.type_message = moveUp;
    messageBox.put_message(test_msg);

    // Will be 3 messages: departingFloor 3, arriveAtFloor 1, switchDirection
    messageBox.grab_message(scheduler_subsystem);
    messageBox.grab_message(scheduler_subsystem);
    messageBox.grab_message(scheduler_subsystem);

    // Send transient fault, currently at floor 1, except transient at floor 2
    test_msg.from = floor_subsystem;
    test_msg.send_to = elevator_subsystem;
    test_msg.type_message = transientFaultOpen;
    messageBox.put_message(test_msg);

    // Will be 2 messages: arriveAtFloor 2, departingFloor 2
    messageBox.grab_message(scheduler_subsystem);
    messageBox.grab_message(scheduler_subsystem);

    // Test hard fault, should terminate elevator by itself
    test_msg.from = scheduler_subsystem;
    test_msg.send_to = elevator_subsystem;
    test_msg.type_message = hardFault;
    messageBox.put_message(test_msg);

    // From floor 2, try to drop off to floor 3, but will fail because of hard fault
    test_msg.from = scheduler_subsystem;
    test_msg.send_to = elevator_subsystem;
    test_msg.floor = 2;
    test_msg.car_button = 3;
    test_msg.type_message = dropoffAtFloor;
    messageBox.put_message(test_msg);

    // Join the thread
    elevatorThread.join();

    // Test correct elevator output (i.e. all floors were reached with proper moving up/down messages)
    std::string output = buffer.str();
    int occurrences = 0;

    assert(output.find("Elevator1: received request to move up from floor: 2") != std::string::npos);
    assert(output.find("Elevator1: moving up!") != std::string::npos);

    std::string::size_type pos = 0;
    std::string target = "Elevator1: stopped at floor: 2";
    while ((pos = output.find(target, pos )) != std::string::npos) {
            ++ occurrences;
            pos += target.length();
    }
    assert(occurrences == 1); // should stop at floor 1 (as elevators now start at floor 2)

    assert(output.find("Elevator1: stopped at floor: 2") != std::string::npos);
    assert(output.find("Elevator1: stopped at floor: 3") != std::string::npos);
    assert(output.find("Elevator1: moving down!") != std::string::npos);
    assert(output.find("Elevator1: stopped at floor: 1") != std::string::npos);
    assert(output.find("Elevator1: Doors cannot open...Waiting 5 seconds to resolve...") != std::string::npos);
    assert(output.find("Elevator1: Doors open, resuming operation!") != std::string::npos);
    assert(output.find("Elevator1: Could not reach floor: 2") != std::string::npos);
    assert(output.find("Elevator1: HARD FAULT!!! TERMINATING...") != std::string::npos);

    // Restore std::cout
    std::cout.rdbuf(oldCout);

    std::cout << "Test Passed!" << std::endl;

    return 0;
}
