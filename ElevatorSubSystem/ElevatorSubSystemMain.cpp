/**
 * Implements the main function for the elevator subsystem.
 * 
 * This is because there is also a main in the unit testing, causing
 * multiple definitions of 'main'.
 * 
 * @author Karran Dhillon 101229275, Abdullah Baseem 101220723
 * @version 1.0 - Project Iter3
 */

#include "ElevatorSubSystem.h"

extern std::chrono::steady_clock::time_point passenger_start_time;

// static variable initilization
in_addr_t InetAddress::elevatorHost  = inet_addr("127.0.0.1");
in_addr_t InetAddress::schedulerHost = inet_addr("127.0.0.1");
in_addr_t InetAddress::guiHost       = inet_addr("127.0.0.1");
in_addr_t InetAddress::floorHost     = inet_addr("127.0.0.1");

// Main function to start up each elevator
int main(int argc, char ** argv) {
    InetAddress::populateIP(MACHINE_IP_FILE_PATH);
    std::cout << "Starting all elevators..." << std::endl;
    
    // Create message boxes, elevator threads, and mailman send/receive threads
    MessageBox msg_box1;
    MessageBox msg_box2;
    MessageBox msg_box3;
    MessageBox msg_box4;
    ElevatorSubSystem::ElevatorSubSystemContext elevator1(msg_box1, 1);
    ElevatorSubSystem::ElevatorSubSystemContext elevator2(msg_box2, 2);
    ElevatorSubSystem::ElevatorSubSystemContext elevator3(msg_box3, 3);
    ElevatorSubSystem::ElevatorSubSystemContext elevator4(msg_box4, 4);
    std::thread elevator_thread1(std::ref(elevator1), "Elevator1");
    std::thread elevator_thread2(std::ref(elevator2), "Elevator2");
    std::thread elevator_thread3(std::ref(elevator3), "Elevator3");
    std::thread elevator_thread4(std::ref(elevator4), "Elevator4");
    Mailman mailman1(ELEVATOR_1_PORT, msg_box1, elevator_subsystem);
    Mailman mailman2(ELEVATOR_2_PORT, msg_box2, elevator_subsystem);
    Mailman mailman3(ELEVATOR_3_PORT, msg_box3, elevator_subsystem);
    Mailman mailman4(ELEVATOR_4_PORT, msg_box4, elevator_subsystem);
    std::thread mailman_receive1(&Mailman::startReceive, &mailman1);
    std::thread mailman_send1(&Mailman::startSend, &mailman1);
    std::thread mailman_receive2(&Mailman::startReceive, &mailman2);
    std::thread mailman_send2(&Mailman::startSend, &mailman2);
    std::thread mailman_receive3(&Mailman::startReceive, &mailman3);
    std::thread mailman_send3(&Mailman::startSend, &mailman3);
    std::thread mailman_receive4(&Mailman::startReceive, &mailman4);
    std::thread mailman_send4(&Mailman::startSend, &mailman4);

    // Wait for all threads to finish
    mailman_receive1.join();
    mailman_send1.join();
    elevator_thread1.join();
    mailman_receive2.join();
    mailman_send2.join();
    elevator_thread2.join();
    mailman_receive3.join();
    mailman_send3.join();
    elevator_thread3.join();
    mailman_receive4.join();
    mailman_send4.join();
    elevator_thread4.join();

    std::chrono::steady_clock::time_point elevator_stop_time = std::chrono::steady_clock::now();

    std::cout << "Total time to move all passengers: "
              << std::chrono::duration_cast<std::chrono::seconds>(elevator_stop_time - passenger_start_time).count() << "s"
              << std::endl;

    std::cout << "Total number of movements (accelerations up or down): " << std::endl
              << "Elevator 1: " << elevator1.getNumMovements() << std::endl
              << "Elevator 2: " << elevator2.getNumMovements() << std::endl
              << "Elevator 3: " << elevator3.getNumMovements() << std::endl
              << "Elevator 4: " << elevator4.getNumMovements() << std::endl
              << "Total:      " << elevator1.getNumMovements() + elevator2.getNumMovements() + elevator3.getNumMovements() + elevator4.getNumMovements() << std::endl;
    std::cout << std::endl;
    std::cout << "Mean event time (time to service each request / total requests): " << std::endl
              << "Elevator 1: " << elevator1.getMeanEventTime() / 1000 << "s" << std::endl // divide by 1000 as getMeanEventTime() in miliseconds
              << "Elevator 2: " << elevator2.getMeanEventTime() / 1000 << "s" << std::endl
              << "Elevator 3: " << elevator3.getMeanEventTime() / 1000 << "s" << std::endl
              << "Elevator 4: " << elevator4.getMeanEventTime() / 1000 << "s" << std::endl
              << "Average:    " << (elevator1.getMeanEventTime() + elevator2.getMeanEventTime() + elevator3.getMeanEventTime() + elevator4.getMeanEventTime()) / (4*1000) << "s" <<  std::endl;
    std::cout << "All elevator threads terminated, main terminating..." << std::endl;

    return 0;

}