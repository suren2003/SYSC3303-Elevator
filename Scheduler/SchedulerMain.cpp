/**
 * This file is responsible for starting the SchedulerContext and its mailmen.
 * 
 * @author Connor Quinlan, 101236956
 * @version 1.0 - Project Iter3
 */

 #include "Scheduler.h"

// static variable initilization
in_addr_t InetAddress::elevatorHost  = inet_addr("127.0.0.1");
in_addr_t InetAddress::schedulerHost = inet_addr("127.0.0.1");
in_addr_t InetAddress::guiHost       = inet_addr("127.0.0.1");
in_addr_t InetAddress::floorHost     = inet_addr("127.0.0.1");

 int main()
 {
    InetAddress::populateIP(MACHINE_IP_FILE_PATH);
    MessageBox message_box;

    // Start Scheduler thread
    Scheduler::SchedulerContext scheduler(message_box);
    std::thread scheduler_thread(std::ref(scheduler), "SchedulerTest");

    // Start mailmen for Scheduler
    Mailman mailman_floor(SCHEDULER_W_FLOOR_PORT, message_box, scheduler_subsystem);
    Mailman mailman_elevator(SCHEDULER_W_ELEVATOR_PORT, message_box, scheduler_subsystem);
    std::thread rcv_floor(&Mailman::startReceive, &mailman_floor);
    std::thread rcv_elevator(&Mailman::startReceive, &mailman_elevator);
    std::thread send_thread(&Mailman::startSend, &mailman_floor);

    rcv_floor.join();
    rcv_elevator.join();
    send_thread.join();

    scheduler_thread.join();

    return 0;
 }