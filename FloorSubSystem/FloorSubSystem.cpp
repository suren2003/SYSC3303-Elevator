/**
 * The FloorSubSystem class is responsible for parsing data from the data.csv file,
 * and relay all the messages to the Scheduler class. 
 * The FloorSubSystem class then receives message from the Scheduler class.
 * 
 * @author Connor Quinlan 101236956, Abdullah Baseem 101220723, Suren Kulasegaram, 101220595
 * @version 1.0 - Project Iter5
 */

#include "FloorSubSystem.h"

/**
    * parseTime() function that converts the time string from the data.csv file
    * 
    * @param timeStr string representing the timestamp of the message
    * @param time a reference to an array that gets populated with the time
    */
void FloorSubSystem::parseTime(const std::string& timeStr, int time[4]) {
    sscanf(timeStr.c_str(), "%d:%d:%d.%d", &time[0], &time[1], &time[2], &time[3]);
}

/**
 * loadMessageFromCSV() function that receives a file path and returns a vector of message_t structs
 * 
 * @param filepath the path to the file that will be parsed
 * 
 * @return a vector of message_t for each CSV request.
*/
std::map<int, std::vector<message_t>> FloorSubSystem::loadMessagesFromCSV(const std::string& filePath) {
    std::map<int, std::vector<message_t>> messages; // Create map to store the vector of messages for each floor

    // Initialize map with 22 floors, each with an empty vector
    for (int i = 1; i <= 22; ++i) {
        messages[i] = std::vector<message_t>(); // Explicitly setting an empty vector
    }

    std::ifstream file(filePath); // Open file
    if (!file.is_open()) {
        std::cerr << "Error opening file!" << std::endl;
        return messages;
    }

    std::string line;
    std::getline(file, line); // Skip the header line

    // Loop through the file line by line creating messages for each entry
    while (std::getline(file, line)) {
        std::istringstream ss(line);
        std::string timeStr, floorStr, floorButtonStr, carButtonStr, status;

        std::getline(ss, timeStr, ',');
        std::getline(ss, floorStr, ',');
        std::getline(ss, floorButtonStr, ',');
        std::getline(ss, carButtonStr, ',');
        std::getline(ss, status, ',');

        message_t msg;
        parseTime(timeStr, msg.time);
        msg.floor = static_cast<unsigned short>(std::stoi(floorStr));
        msg.floor_button = (floorButtonStr == "Up") ? up : down;
        msg.car_button = static_cast<unsigned short>(std::stoi(carButtonStr));

        // floor will use message type to determine what to do with the message
        if (status == "good") msg.type_message = (floorButtonStr == "Up") ? moveUp : moveDown;
        else msg.type_message = (status == "hardFault") ? hardFault : (status == "transientFaultOpen") ? transientFaultOpen : transientFaultClose;

        // Set "from" and "send_to" fields
        msg.from = floor_subsystem;
        msg.send_to = scheduler_subsystem;

        messages[msg.floor].push_back(msg);
    }

    // Close file and return vector of messages
    file.close();
    return messages;
}

/**
 * operator() function that sends messages to the Scheduler.
 * It then receives the messages from the Scheduler
 * 
 * @param name the name of the floor subsystem
 * @param filename_path relative path to the CSV data
*/
void FloorSubSystem::operator()( const std::string& name, std::vector<message_t>& messages ) {
    auto start_time = std::chrono::steady_clock::now();

    // Seed the random number generator with a different value for each thread
    std::random_device rd;
    std::mt19937 gen(rd() + std::hash<std::thread::id>()(std::this_thread::get_id()));
    std::uniform_int_distribution<> dis(1, 3);

    for (auto& msg : messages) {
        // Calculate the delay based on the message time
        int delay_ms = msg.time[0] * 3600000 + msg.time[1] * 60000 + msg.time[2] * 1000 + msg.time[3];
        auto current_time = std::chrono::steady_clock::now();
        auto elapsed_time = std::chrono::duration_cast<std::chrono::milliseconds>(current_time - start_time).count();
        int sleep_time = delay_ms - elapsed_time;

        if (sleep_time > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(sleep_time));
        }
        // handle faults
        if (msg.type_message == transientFaultOpen || msg.type_message == transientFaultClose || msg.type_message == hardFault) {
            message_t error_msg = msg;
            msg.type_message = (msg.floor_button == up) ? moveUp : moveDown;
            error_msg.send_to = elevator_subsystem;
            error_msg.elevator_num = dis(gen);      // random number betweeen {1, 2, 3}
            std::cout << name << ": Error found for elevator " << error_msg.elevator_num << ". Sending message" << std::endl;
            message_box.put_message(error_msg);
        }
        // Put message for scheduler to analyze current floor, direction, floor to go to
        std::cout << name << ": Floor button pressed (direction: " << (!msg.floor_button ? "up" : "down") << "), requesting elevator at floor: " << msg.floor << std::endl;
        std::cout << name << ": Waiting for elevator..." << std::endl;
        message_box.put_message(msg);

        // Confirm pick up of passenger
        message_t received_msg = message_box.grab_message(floor_subsystem);

        while (received_msg.type_message == reRequestElevator) {
            std::cout << name << ": Request not serviced. Requesting elevator again" << std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(5000));  // sleep for 5s before re requesting
            message_box.put_message(msg); // re request elevator

            std::cout << name << ": Floor button pressed (direction: " << (!msg.floor_button ? "up" : "down") << "), requesting elevator at floor: " << msg.floor << std::endl;
            std::cout << name << ": Waiting for elevator..." << std::endl;

            received_msg = message_box.grab_message(floor_subsystem);
        }

        std::cout << name << ": Elevator arrived" << std::endl;
        std::cout << name << ": Car button pressed. Proceed to floor: " << msg.car_button << std::endl;
    }

    std::cout << "(" << std::this_thread::get_id() << ") " << name << " terminating..." << std::endl;
}
