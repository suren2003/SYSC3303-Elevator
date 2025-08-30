/**
* Implements the main function for the Gui subsystem.
* 
* This is because there is also a main in the unit testing, causing
* multiple definitions of 'main'.
* 
* @author Abdullah Baseem 101220723
* @version 1.0 - Project Iter5
*/

#include "GuiSubSystem.h"

// static variable initilization
in_addr_t InetAddress::elevatorHost  = inet_addr("127.0.0.1");
in_addr_t InetAddress::schedulerHost = inet_addr("127.0.0.1");
in_addr_t InetAddress::guiHost       = inet_addr("127.0.0.1");
in_addr_t InetAddress::floorHost     = inet_addr("127.0.0.1");

int main(int argc, char ** argv) {
    InetAddress::populateIP(MACHINE_IP_FILE_PATH);
    std::cout << "Starting Gui..." << std::endl;

    // Create message box, gui, and mailman threads
    MessageBox msg_box;
    GuiSubSystem gui(msg_box);
    std::thread gui_thread(gui, "gui");
    Mailman mailman1(GUI_PORT, msg_box, gui_subsystem);
    std::thread mailman_receive1(&Mailman::startReceive, &mailman1);
    std::thread mailman_send1(&Mailman::startSend, &mailman1);

    // Wait for all threads to finish
    mailman_receive1.join();
    mailman_send1.join();
    gui_thread.join();

    return 0;

}