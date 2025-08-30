/**
 * The FloorSubSystem class is responsible for parsing data from the data.csv file,
 * and relay all the messages to the Scheduler class. 
 * The FloorSubSystem class then receives message from the Scheduler class.
 * 
 * @author Suren Kulasegaram, 101220595
 * @version 1.0 - Project Iter3
 */

 #include "FloorSubSystem.h"

// static variable initilization
in_addr_t InetAddress::elevatorHost  = inet_addr("127.0.0.1");
in_addr_t InetAddress::schedulerHost = inet_addr("127.0.0.1");
in_addr_t InetAddress::guiHost       = inet_addr("127.0.0.1");
in_addr_t InetAddress::floorHost     = inet_addr("127.0.0.1");


int main() {
    InetAddress::populateIP(MACHINE_IP_FILE_PATH);
    // Use these temp objects to use loadMessagesFromCSV
    MessageBox temp_msg_box;
    FloorSubSystem temp_floor(temp_msg_box);
    std::map<int, std::vector<message_t>> messages = temp_floor.loadMessagesFromCSV(FILENAME); // Load all messages from CSV

    // ---------- Storage for all objects and threads ----------
    std::array<MessageBox, 22> msg_boxes;
    std::vector<std::unique_ptr<FloorSubSystem>> floor_objects(22); // Use unique_ptr for dynamic allocation
    std::vector<Mailman> mailman_objects;
    mailman_objects.reserve(22); // Reserve space for 22 elements
    std::array<std::thread, 22> floor_threads;
    std::array<std::thread, 22> mailman_receiver_threads;
    std::array<std::thread, 22> mailman_sender_threads;

    // Create 22 floor subsystems
    for (int i = 0; i < NUM_OF_FLOORS; i++) {
        floor_objects[i] = std::make_unique<FloorSubSystem>(msg_boxes[i]);
        mailman_objects.emplace_back(FLOOR_PORT(i + 1), msg_boxes[i], floor_subsystem);
        floor_threads[i] = std::thread(std::ref(*floor_objects[i]), "Floor " + std::to_string(i + 1), std::ref(messages[i + 1]));
        mailman_receiver_threads[i] = std::thread(&Mailman::startReceive, &mailman_objects[i]);
        mailman_sender_threads[i] = std::thread(&Mailman::startSend, &mailman_objects[i]);
    }

    // ------- Wait for all floor threads to finish -------
    // floor threads will finish when they have sent all messages
    for (int i = 0; i < NUM_OF_FLOORS; i++) {
        floor_threads[i].join();
    }

    std::cout << "All floor threads have finished" << std::endl;

    // Send termination messages to Mailman threads
    message_t terminate_msg = {};
    terminate_msg.type_message = terminate_thread;

    for (int i = 0; i < NUM_OF_FLOORS; i++) {
        // send termination to end the sender
        terminate_msg.from = floor_subsystem;
        terminate_msg.send_to = scheduler_subsystem;
        msg_boxes[i].put_message(terminate_msg);
        std::cout << "Sending msg to scheduler from floor " << i + 1 << std::endl;

        // send message to receiver to end receiver
        // terminate receiver
        terminate_msg.send_to = floor_subsystem;
        terminate_msg.from    = scheduler_subsystem;
        terminate_msg.type_message = terminate_thread;

        std::vector<uint8_t> in(sizeof(message_t));
        DatagramPacket terminatePacket(in, in.size(), InetAddress::getLocalHost(), FLOOR_PORT(i + 1));
        mailman_objects[i].convertToPacket(terminate_msg, terminatePacket);
        DatagramSocket sendSocket;
        sendSocket.send(terminatePacket);
    }

    std::cout << "All termination messages have been sent" << std::endl;

    // Wait for all Mailman threads to finish
    for (int i = 0; i < NUM_OF_FLOORS; i++) {
        mailman_sender_threads[i].join();
        std::cout << "Mailman sender thread " << i + 1 << " has finished" << std::endl;
    }

    for (int i = 0; i < NUM_OF_FLOORS; i++) {
        mailman_receiver_threads[i].join();
        std::cout << "Mailman receiver thread " << i + 1 << " has finished" << std::endl;
    }

    std::cout << "All Mailman threads have finished" << std::endl;


    
    return 0;
}