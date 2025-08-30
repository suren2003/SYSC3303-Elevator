/**
* The GuiSubSystem class is responsible for receiving messages from all SubSystems
* and printing out the necessary ones.
* 
* @author Abdullah Baseem, 101220723
* @version 1.0 - Project Iter5
*/

#include "GuiSubSystem.h"

// Define colors for text
#define RED      "\033[1;31m" // HARD FAULT
#define GREEN    "\033[1;32m" // Elevator1
#define YELLOW   "\033[1;33m" // Elevator2
#define MAGENTA  "\033[1;35m" // Elevator3
#define CYAN     "\033[1;36m" // Elevator4
#define RESET   "\033[0m"

/**
 * operator() function that acts as the "main" for the gui subsystem.
 * 
 * @param name the name of the gui subsystem
 */
void GuiSubSystem::operator()( const std::string& name){
    while(true){
        if(terminatesReceived == (22 + 3)){ // 22 for each floor (note: first elevator is terminated directly, so we only get 3 requests)
            std::cout << "All floors and elevators terminated, GUI terminating..." << std::endl;
            // terminate mailman receiver and sender thread
            message_t msg;
            msg.send_to = gui_subsystem;
            msg.from    = gui_subsystem;
            msg.type_message = terminate_gui;
            message_box.put_message(msg);
            return;
        }
        message_t msg = message_box.grab_message(gui_subsystem); // blocking call
        // Change print color based off elevator number
        std::string color;
        switch(msg.elevator_num){
            case 1:
                color = GREEN;
                break;
            case 2:
                color = YELLOW;
                break;
            case 3:
                color = MAGENTA;
                break;
            case 4:
                color = CYAN;
                break;
            default:
                break;
        }
        // print message based off message type received
        switch(msg.type_message){
            case terminate_gui:
                return;
            case terminate_thread:
                terminatesReceived++;
                break;
            case moveUp:
            case moveDown:
                std::cout << "Floor " << msg.floor << " requesting elevator" << std::endl;
                break;
            case departingFloorDown:
                std::cout << color << "Elevator" << msg.elevator_num << ": Heading down from floor " << msg.floor << RESET << std::endl;
                break;
            case departingFloorUp:
                std::cout << color << "Elevator" << msg.elevator_num << ": Heading up from floor " << msg.floor << RESET << std::endl;
                break;
            case arrivedAtFloor:
                std::cout << color << "Elevator" << msg.elevator_num << ": Arrived at floor " << msg.floor << RESET << std::endl;
                break;
            case transientFaultClose:
            case transientFaultOpen:
                std::cout << color << "Elevator" << msg.elevator_num << ": Doors are stuck, waiting 5 seconds to resolve... " << RESET << std::endl;
                for (int i = 5; i >= 1; --i) {
                    std::cout << color << i << RESET<< std::endl;
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                }
                std::cout << color << "Elevator" << msg.elevator_num << ": Doors working, resuming operation!" << RESET << std::endl;
                break;
            case hardFault:
                std::cout << RED << "Scheduler: HARD FAULT detected on elevator " << msg.elevator_num << ". Reassigning requests" << RESET << std::endl;
                break;
            default:
                break;
        }
    }
}