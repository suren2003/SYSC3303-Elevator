/**
 * This unit testing file will test the GuiSubSystem.cpp
 * file to ensure the functions and its capabilities are
 * working as expected. The "assert.h" library will be used.
 * GuiSubSystem outputs each message it receives so we'll
 * send a message and capture the output to ensure it is same as
 * the message we sent
 * 
 * @author Abdullah Baseem, 101220723
 * @version 1.0 - Project Iter5
 */


 #include "../MessageBox/MessageBox.h"
 #include "../GuiSubSystem/GuiSubSystem.h"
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

 int main(int argc, char ** argv) {
    MessageBox message_box;
 
    GuiSubSystem gui(message_box);
 
    std::cout << "Gui Unit Test starting..." << std::endl;
 
    // Redirect std::cout to capture output
    std::ostringstream buffer;
    std::streambuf* oldCout = std::cout.rdbuf(buffer.rdbuf());
 
    std::thread gui_thread(gui, "GuiTest");
 
    // Allow the thread some time to start
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    message_t msg;
    // Send different type of dummy messages and verify print output
    msg.from = floor_subsystem;
    msg.send_to = gui_subsystem;
    msg.floor = 2;
    msg.floor_button = up;
    msg.type_message = moveUp;
    message_box.put_message(msg);

    msg.from = elevator_subsystem;
    msg.send_to = gui_subsystem;
    msg.floor = 2;
    msg.elevator_num = 1;
    msg.type_message = departingFloorUp;
    message_box.put_message(msg);

    msg.from = elevator_subsystem;
    msg.send_to = gui_subsystem;
    msg.floor = 2;
    msg.elevator_num = 1;
    msg.type_message = arrivedAtFloor;
    message_box.put_message(msg);

    msg.from = elevator_subsystem;
    msg.send_to = gui_subsystem;
    msg.floor = 2;
    msg.elevator_num = 1;
    msg.type_message = transientFaultOpen;
    message_box.put_message(msg);

    msg.from = scheduler_subsystem;
    msg.send_to = gui_subsystem;
    msg.type_message = terminate_gui;
    message_box.put_message(msg);
 
    // Join the thread
    gui_thread.join();
 
    // Test correct gui output 
    std::string output = buffer.str();
 
    assert(output.find("Floor 2 requesting elevator") != std::string::npos);
    assert(output.find("Elevator1: Heading up from floor 2") != std::string::npos);
    assert(output.find("Elevator1: Arrived at floor 2") != std::string::npos);
    assert(output.find("Elevator1: Doors are stuck, waiting 5 seconds to resolve... ") != std::string::npos);
    assert(output.find("Elevator1: Doors working, resuming operation!") != std::string::npos);
 
    // Restore std::cout
    std::cout.rdbuf(oldCout);
 
    std::cout << "Test Passed!" << std::endl;
 
    return 0;
}
 