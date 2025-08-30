/**
 * The Scheduler class is responsible for routing each elevator
 * to requested floors and coordinating elevators in such a way to minimize
 * waiting times for people moving between floors.
 * The scheduler uses the MessageBox class to send and receive message from both
 * the FloorSubSystem, and ElevatorSubSystem classes.
 *
 * @author George Papoutsis 101235880; Connor Quinlan 101236956
 * @version 1.0 - Project Iter5
 */

#include "../Misc.h"
#include "Scheduler.h"

#define FAULT_TIME 60000
#define ELEVATOR_CAPACITY 3

using namespace Scheduler;

// Initialize the state (i.e. set to null)
const State *IdleState::__state = nullptr;
const char *const IdleState::__name = "Initial";
const State *ElevatorMovingUp::__state = nullptr;
const char *const ElevatorMovingUp::__name = "MoveElevatorUpward";
const State *ElevatorMovingDown::__state = nullptr;
const char *const ElevatorMovingDown::__name = "MoveElevatorDownward";

/**
 * Constructor for the Scheduler class
 *
 * @param a_message_box reference to the shared MessageBox object shared by all threads
 */
SchedulerContext::SchedulerContext(MessageBox &a_message_box) : message_box(a_message_box)
{
    // set each initial state of scheduler to idle
    states[0] = IdleState::ref();
    states[1] = IdleState::ref();
    states[2] = IdleState::ref();
    states[3] = IdleState::ref();

    // set the initial floor for each elevator
    elevator_floors[0] = 1;
    elevator_floors[1] = 1;
    elevator_floors[2] = 1;
    elevator_floors[3] = 1;

    // set the initial fault status to false for all elevators
    isFaulted[0] = false;
    isFaulted[1] = false;
    isFaulted[2] = false;
    isFaulted[3] = false;
}

/**
 * operator() function that acts as the "main" for the scheduler subsystem.
 *
 * This functor can also be imaged as the IdleState's "do" in the state machine
 * as it will wait till a request is received and proceed accordingly
 *
 * @param name the name of the scheduler subsystem
 */
void SchedulerContext::operator()(const std::string &name)
{
    ///// SETTING UP TIMERS /////
    timer_t timers;
    auto now = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch());
    timers.last_time = static_cast<int>(duration.count());
    timers.elevator_timers[0] = FAULT_TIME; timers.elevator_timers[1] = FAULT_TIME; timers.elevator_timers[2] = FAULT_TIME; timers.elevator_timers[3] = FAULT_TIME;
    //////////////////////////////////////////

    //// BLOCK USED ONLY FOR TERMINATION ////
    bool readyToTerminate = false;
    DatagramSocket sendSocket;
    std::vector<uint8_t> data(sizeof(message_t));
    DatagramPacket sendPacket(data, data.size(), InetAddress::getLocalHost(), SCHEDULER_W_ELEVATOR_PORT);
    Mailman mailman(9000, message_box, scheduler_subsystem);
    ///////////////////////////////////////

    while (true)
    {
        message_t msg;

        if ((requests[0].size() == 0 || isFaulted[0]) && (requests[1].size() == 0 || isFaulted[1]) && (requests[2].size() == 0 || isFaulted[2]) && (requests[3].size() == 0 || isFaulted[3]) && readyToTerminate == true) {
            // Relay Termination message to all elevators
            msg.send_to = elevator_subsystem;
            msg.from = scheduler_subsystem;
            msg.elevator_num = 1;
            msg.type_message = terminate_thread;
            message_box.put_message(msg);

            // after sending termination to elevator 1, mailman_send terminates
            // need to manually forward terminations to elevators 2 and 3
            // Forward message:
            int forward_port = 0;
            std::vector<uint8_t> data(sizeof(message_t));
            DatagramSocket sendSocket; // dynamically allocated socket


            // forward terminate to elevator 2
            forward_port = ELEVATOR_2_PORT;
            msg.elevator_num = 2;
            DatagramPacket sendPacket(data, data.size(), InetAddress::getElevatorHost(), forward_port);
            mailman.convertToPacket(msg, sendPacket);
            try
            {
                sendSocket.send(sendPacket);
            } catch (const std::runtime_error& e) {
                std::cerr << e.what();
                exit(1);
            }

            // forward terminate to elevator 3
            forward_port = ELEVATOR_3_PORT;
            msg.elevator_num = 3;
            DatagramPacket sendPacket2(data, data.size(), InetAddress::getElevatorHost(), forward_port);
            mailman.convertToPacket(msg, sendPacket2);
            try
            {
                sendSocket.send(sendPacket2);
            } catch (const std::runtime_error& e) {
                std::cerr << e.what();
                exit(1);
            }

            // forward terminate to elevator 4
            forward_port = ELEVATOR_4_PORT;
            msg.elevator_num = 4;
            DatagramPacket sendPacket3(data, data.size(), InetAddress::getElevatorHost(), forward_port);
            mailman.convertToPacket(msg, sendPacket3);
            try
            {
                sendSocket.send(sendPacket3);
            } catch (const std::runtime_error& e) {
                std::cerr << e.what();
                exit(1);
            }

            // Relay terminate to other mailman
            msg.send_to = scheduler_subsystem;
            msg.from = elevator_subsystem;
            mailman.convertToPacket(msg, sendPacket);
            sendSocket.send(sendPacket);

            std::cout << "Scheduler: terminating..." << std::endl;
            return; // Terminate Scheduler
        }

        std::cout << "Scheduler: idle, waiting for requests..." << std::endl;

        msg = message_box.grab_message(scheduler_subsystem); // blocking call
        
        if (msg.from == elevator_subsystem) {
            timers.elevator_timers[msg.elevator_num - 1] = FAULT_TIME;
        }

        for (unsigned long i = 0; i < 4; i++) {
            if (requests[i].size() == 0) {
                timers.elevator_timers[i] = FAULT_TIME;
            }
        }

        detectFaults(&timers);

        // Process the request:
        // A request is like an "event" in our single process multi-threaded environment.
        // It will invoke a state transition based on the current state and input values

        printReceivedRequest(msg); // Print message details

        // Respond to received messages and potentially switch state
        switch (msg.type_message)
        {
        case moveUp: // requesting the elevator to move up
            moveUpFunc(msg);
            break;
        case moveDown: // requesting elevator to move down
            moveDownFunc(msg);
            break;
        case switchDirection:
            pickupAll(msg);
            break;
        case arrivedAtFloor: // elevator says it arrived at floor
            states[msg.elevator_num - 1] = states[msg.elevator_num - 1]->arrivedAtFloor(*this, msg);
            break;
        case departingFloorUp: // elevator says it departed upward
            states[msg.elevator_num - 1] = states[msg.elevator_num - 1]->departedUpward(*this, msg);
            break;
        case departingFloorDown: // elevator says it departed downward
            states[msg.elevator_num - 1] = states[msg.elevator_num - 1]->departedDownward(*this, msg);
            break;
        case stayIdle: // stay in the idle state
            pickupAll(msg);
            break;
        case terminate_thread: // scheduler is requesting us to terminate
            readyToTerminate = true;
            break;
        default: // invalid messages, cannot comprehend.
            std::cout << "Scheduler: error -> received an erroneous message" << std::endl;
            throw std::runtime_error(std::string("Scheduler: received an invalid request; terminating..."));
            break;
        };
    }
}

/**
 * Function to relay moveUp message from the floor to the best elevator
 *
 * @param msg   the message passed to the Scheduler
 */
void SchedulerContext::moveUpFunc(message_t msg)
{
    int selected_elevator_num = 0;

    // SELECT ELEVATOR ///////////////////////////////////////////////////////////////
    for (int i = 0; i < 4; i++) {
        if (selected_elevator_num == 0 && requests[i].size() < ELEVATOR_CAPACITY && !isFaulted[i]) {
            selected_elevator_num = i + 1;
        }
        else if (selected_elevator_num > 0 && requests[i].size() < ELEVATOR_CAPACITY && !isFaulted[i]) {
            if (requests[i].size() < requests[selected_elevator_num - 1].size()) {
                selected_elevator_num = i + 1;
            }
        }
    }
    //////////////////////////////////////////////////////////////////////////////////

    // Send reRequestElevator if no available elevator
    if (selected_elevator_num == 0) {
        msg.type_message = reRequestElevator;
        msg.from = scheduler_subsystem;
        msg.send_to = floor_subsystem;
        message_box.put_message(msg);
        std::cout << "Scheduler: Elevators at max capacity! Cannot service moveUp request until space clears." << std::endl;
        std::cout << "(Details) PickupFloor: " << msg.floor << " DropoffFloor: " << msg.car_button << std::endl;
        return;
    }

    // Add the request to the requests vector
    request_t request;
    request.pickupFloor = msg.floor;
    request.dropOffFloor = msg.car_button;
    request.status = 0;
    requests[selected_elevator_num - 1].push_back(request);

    // Send the message along to the elevator subsystem with the correct elevator
    msg.send_to = elevator_subsystem;
    msg.from = scheduler_subsystem;
    msg.elevator_num = selected_elevator_num;
    message_box.put_message(msg);

    std::cout << "Scheduler: Assignment moveUp to Elevator: " << selected_elevator_num << std::endl;
    std::cout << "(Details) PickupFloor: " << msg.floor << " DropoffFloor: " << msg.car_button << std::endl;
}

/**
 * Function to relay moveDown message from the floor to the best elevator
 *
 * @param msg   the message passed to the Scheduler
 */
void SchedulerContext::moveDownFunc(message_t msg)
{
    int selected_elevator_num = 0;

    // SELECT ELEVATOR ///////////////////////////////////////////////////////////////
    for (int i = 0; i < 4; i++) {
        if (selected_elevator_num == 0 && requests[i].size() < ELEVATOR_CAPACITY && !isFaulted[i]) {
            selected_elevator_num = i + 1;
        }
        else if (selected_elevator_num > 0 && requests[i].size() < ELEVATOR_CAPACITY && !isFaulted[i]) {
            if (requests[i].size() < requests[selected_elevator_num - 1].size()) {
                selected_elevator_num = i + 1;
            }
        }
    }
    //////////////////////////////////////////////////////////////////////////////////

    // Send reRequestElevator if no available elevator
    if (selected_elevator_num == 0) {
        msg.type_message = reRequestElevator;
        msg.from = scheduler_subsystem;
        msg.send_to = floor_subsystem;
        message_box.put_message(msg);
        std::cout << "Scheduler: Elevators at max capacity! Cannot service moveDown request until space clears." << std::endl;
        std::cout << "(Details) PickupFloor: " << msg.floor << " DropoffFloor: " << msg.car_button << std::endl;
        return;
    }

    // Add the request to the requests vector
    request_t request;
    request.pickupFloor = msg.floor;
    request.dropOffFloor = msg.car_button;
    request.status = 0;
    requests[selected_elevator_num - 1].push_back(request);

    // Send the message along to the elevator subsystem with the correct elevator
    msg.send_to = elevator_subsystem;
    msg.from = scheduler_subsystem;
    msg.elevator_num = selected_elevator_num;
    message_box.put_message(msg);

    std::cout << "Scheduler: Assignment moveDown to Elevator: " << selected_elevator_num << std::endl;
    std::cout << "(Details) PickupFloor: " << msg.floor << " DropoffFloor: " << msg.car_button << std::endl;
}

/**
 * Pickup all passengers at a given floor in the message from the elevator
 *
 * @param msg   the message passed to the Scheduler
 */
void SchedulerContext::pickupAll(message_t msg)
{
    // Filter through all pickups at the given floor and service them
    for (long unsigned i = 0; i < requests[msg.elevator_num - 1].size(); ++i) {
        if (requests[msg.elevator_num - 1][i].pickupFloor == msg.floor) {
            if (requests[msg.elevator_num - 1][i].status == 0) {
                // Set status to picked up
                requests[msg.elevator_num - 1][i].status = 1;

                // Tell elevator which car button is pressed after pickup
                msg.send_to = elevator_subsystem;
                msg.from = scheduler_subsystem;
                msg.type_message = dropoffAtFloor;
                msg.car_button = requests[msg.elevator_num - 1][i].dropOffFloor;
                message_box.put_message(msg);

                // Tell Floor that passenger was picked up
                msg.send_to = floor_subsystem;
                msg.type_message = arrivedAtFloor;
                message_box.put_message(msg);

                std::cout << "Scheduler: Car button pressed in Elevator: " << msg.elevator_num << std::endl;
                std::cout << "(Details) DestinationFloor: " << msg.car_button << std::endl;
            }
        }
    }
}

/**
 * Pickup "UP" passengers at a given floor in the message from the elevator
 *
 * @param msg   the message passed to the Scheduler
 */
void SchedulerContext::pickupUp(message_t msg)
{
    // Filter through up pickups at the given floor and service them
    for (long unsigned int i = 0; i < requests[msg.elevator_num - 1].size(); ++i) {
        if (requests[msg.elevator_num - 1][i].pickupFloor == msg.floor) {
            if (requests[msg.elevator_num - 1][i].dropOffFloor > requests[msg.elevator_num - 1][i].pickupFloor) {
                if (requests[msg.elevator_num - 1][i].status == 0) {
                    // Set status to picked up
                    requests[msg.elevator_num - 1][i].status = 1;

                    // Tell elevator which car button is pressed after pickup
                    msg.send_to = elevator_subsystem;
                    msg.from = scheduler_subsystem;
                    msg.type_message = dropoffAtFloor;
                    msg.car_button = requests[msg.elevator_num - 1][i].dropOffFloor;
                    message_box.put_message(msg);

                    // Tell Floor that passenger was picked up
                    msg.send_to = floor_subsystem;
                    msg.type_message = arrivedAtFloor;
                    message_box.put_message(msg);

                    std::cout << "Scheduler: Car button pressed in Elevator: " << msg.elevator_num << std::endl;
                    std::cout << "(Details) DestinationFloor: " << msg.car_button << std::endl;
                }
            }
        }
    }
}

/**
 * Pickup "DOWN" passengers at a given floor in the message from the elevator
 *
 * @param msg   the message passed to the Scheduler
 */
void SchedulerContext::pickupDown(message_t msg)
{
    // Filter through down pickups at the given floor and service them
    for (long unsigned int i = 0; i < requests[msg.elevator_num - 1].size(); ++i) {
        if (requests[msg.elevator_num - 1][i].pickupFloor == msg.floor) {
            if (requests[msg.elevator_num - 1][i].dropOffFloor < requests[msg.elevator_num - 1][i].pickupFloor) {
                if (requests[msg.elevator_num - 1][i].status == 0) {
                    // Set status to picked up
                    requests[msg.elevator_num - 1][i].status = 1;

                    // Tell elevator which car button is pressed after pickup
                    msg.send_to = elevator_subsystem;
                    msg.from = scheduler_subsystem;
                    msg.type_message = dropoffAtFloor;
                    msg.car_button = requests[msg.elevator_num - 1][i].dropOffFloor;
                    message_box.put_message(msg);

                    // Tell Floor that passenger was picked up
                    msg.send_to = floor_subsystem;
                    msg.type_message = arrivedAtFloor;
                    message_box.put_message(msg);

                    std::cout << "Scheduler: Car button pressed in Elevator: " << msg.elevator_num << std::endl;
                    std::cout << "(Details) DestinationFloor: " << msg.car_button << std::endl;
                }
            }
        }
    }
}

/**
 * Dropoff all passengers who want to get off at the floor in the message
 *
 * @param msg   the message passed to the Scheduler
 */
void SchedulerContext::dropOff(message_t msg)
{
    for (long unsigned int i = 0; i < requests[msg.elevator_num - 1].size(); ++i) {
        if (requests[msg.elevator_num - 1][i].status == 1) {
            if (requests[msg.elevator_num - 1][i].dropOffFloor == msg.floor) {
                if (i >= 0 && i < requests[msg.elevator_num - 1].size()) {
                    requests[msg.elevator_num - 1].erase(requests[msg.elevator_num - 1].begin() + i);
                    i--;
                }
            }
        }
    }
}

/**
 * Get the state of an elevator in the Scheduler state machine
 *
 * @param elevator_num   the elevator in which the status wants to be checked
 */
elevator_status SchedulerContext::getElevatorStatus(int elevator_num)
{
    if (states[elevator_num - 1] == IdleState::ref())
    {
        return elevator_idle_status;
    }
    else if (states[elevator_num - 1] == ElevatorMovingUp::ref())
    {
        return elevator_moving_up_status;
    }
    return elevator_moving_down_status;
}

/**
 * Function for detecting elevator faults
 *
 * @param timers a timer_t* for all timers
 */
void SchedulerContext::detectFaults(timer_t* timers) {
    auto now = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch());
    int time_ms = static_cast<int>(duration.count());
    int difference = time_ms - timers->last_time;
    timers->last_time = time_ms;
    for (long unsigned int i = 0; i < 4; ++i) {
        if (requests[i].size() > 0 && !isFaulted[i]) {
            timers->elevator_timers[i] -= difference;
            if (timers->elevator_timers[i] <= 0) {
                createFault(i + 1);
            }
        }
    }
}

/**
 * Function for acting upon elevator faults
 *
 * @param elevator_num the elevator that is having a fault
 */
void SchedulerContext::createFault(int elevator_num) {
    isFaulted[elevator_num - 1] = true;

    bool peopleOnBoard = false;
    for (request_t request : requests[elevator_num - 1]) {
        if (request.status == 1) {
            peopleOnBoard = true;
            std::cout << "Scheduler: Elevator " << elevator_num << " hard faulted with people on board. SEND HELP" << std::endl;
            break;
        }
    }
    if (!peopleOnBoard) {
        std::cout << "Scheduler: Elevator " << elevator_num << " hard faulted. The maintenance crew is on the way." << std::endl;
    }

    std::cout << "Scheduler: Redirecting necessary requests to other elevators" << std::endl;

    // Send hard fault to GUI
    message_t msg;
    msg.send_to = gui_subsystem;
    msg.from = scheduler_subsystem;
    msg.type_message = hardFault;
    msg.elevator_num = elevator_num;
    std::vector<uint8_t> data(sizeof(message_t));
    DatagramSocket sendSocket; // dynamically allocated socket
    DatagramPacket sendPacket(data, data.size(), InetAddress::getGUIHost(), GUI_PORT);
    Mailman mailman(9044, message_box, scheduler_subsystem);
    mailman.convertToPacket(msg, sendPacket);
    try
    {
        sendSocket.send(sendPacket);
    } catch (const std::runtime_error& e) {
        std::cerr << e.what();
        exit(1);
    }

    for (request_t request : requests[elevator_num - 1]) {
        if (request.status == 0) {
            message_t msg;
            msg.type_message = (request.pickupFloor < request.dropOffFloor) ? moveUp : moveDown;
            msg.floor_button = (msg.type_message == moveUp) ? up : down;
            msg.floor = request.pickupFloor;
            msg.car_button = request.dropOffFloor;
            std::cout << "(Reassignment) ";
            if (msg.type_message == moveUp) {
                moveUpFunc(msg);
            }
            else {
                moveDownFunc(msg);
            }
        }
    }
}

/**
 * Helper function to print out the contents of a received message
 *
 * @param msg a message_t of the received message
 */
void SchedulerContext::printReceivedRequest(message_t msg)
{
    std::cout << "Scheduler: received "; // Print start of message

    // Print the type of message
    switch (msg.type_message)
    {
    case moveUp:
        std::cout << "moveUp";
        break;
    case moveDown:
        std::cout << "moveDown";
        break;
    case dropoffAtFloor:
        std::cout << "dropoffAtFloor";
        break;
    case arrivedAtFloor:
        std::cout << "arrivedAtFloor";
        std::cout << " " << msg.floor;
        std::cout << " for elevator " << msg.elevator_num;
        break;
    case departingFloorUp:
        std::cout << "departingFloorUp";
        std::cout << " for elevator " << msg.elevator_num;
        break;
    case departingFloorDown:
        std::cout << "departingFloorDown";
        std::cout << " for elevator " << msg.elevator_num;
        break;
    case stayIdle:
        std::cout << "stayIdle";
        std::cout << " for elevator " << msg.elevator_num;
        break;
    case terminate_thread:
        std::cout << "terminate_thread" << std::endl;
        return;
    case switchDirection:
        std::cout << "switchDirection";
        std::cout << " for elevator " << msg.elevator_num << std::endl;
        return;
    default: // invalid messages, cannot comprehend.
        std::cout << "DEFAULT";
        break;
    };

    std::cout << " message from the "; // Join parts of message together

    // Print where the message was from
    switch (msg.from)
    {
    case floor_subsystem:
        std::cout << "FloorSubSystem";
        break;
    case elevator_subsystem:
        std::cout << "ElevatorSubSystem";
        break;
    default: // invalid messages, cannot comprehend.
        std::cout << "DEFAULT";
        break;
    };

    std::cout << std::endl;
}

/*************************************************/
/** Idle State Event Implementations */

/**
 * When in the Idle state and the "departingFloorDown" event is invoked
 *
 * @param context reference to the SchedulerContext object
 * @param msg   the message passed to the Scheduler
 *
 * @return the next state that is transitioned to.
 */
const State *IdleState::departedDownward(SchedulerContext &context, message_t msg) const
{
    // Set the current floor
    context.setFloor(msg.floor, msg.elevator_num);
    return ElevatorMovingDown::ref(); // new state to transition to
}

/**
 * When in the Idle state and the "departingFloorUp" event is invoked
 *
 * @param context reference to the SchedulerContext object
 * @param msg   the message passed to the Scheduler
 *
 * @return the next state that is transitioned to.
 */
const State *IdleState::departedUpward(SchedulerContext &context, message_t msg) const
{
    // Set the current floor
    context.setFloor(msg.floor, msg.elevator_num);
    return ElevatorMovingUp::ref(); // new state to transition to
}

/** ElevatorMovingUp State Event Implementations */

/**
 * When in the ElevatorMovingUp state and the "arrivedAtFloor" event is invoked
 *
 * @param context reference to the SchedulerContext object
 * @param msg   the message passed to the Scheduler
 *
 * @return the next state that is transitioned to.
 */
const State *ElevatorMovingUp::arrivedAtFloor(SchedulerContext &context, message_t msg) const
{
    // Actions on the state transition (exit/)
    context.setFloor(msg.floor, msg.elevator_num);

    // Drop off passengers if any at the floor
    context.dropOff(msg);

    // Pickup passengers wanting to go up
    context.pickupUp(msg);

    return IdleState::ref(); // new state to transition to
}

/** ElevatorMovingDown State Event Implementations */

/**
 * When in the ElevatorMovingDown state and the "arrivedAtFloor" event is invoked
 *
 * @param context reference to the SchedulerContext object
 * @param msg   the message passed to the Scheduler
 *
 * @return the next state that is transitioned to.
 */
const State *ElevatorMovingDown::arrivedAtFloor(SchedulerContext &context, message_t msg) const
{
    // Set current floor
    context.setFloor(msg.floor, msg.elevator_num);

    // Drop off passengers if any at the floor
    context.dropOff(msg);

    // Pickup passengers wanting to go down
    context.pickupDown(msg);

    return IdleState::ref(); // new state to transition to
}
