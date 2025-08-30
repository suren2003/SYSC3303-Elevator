/**
 * Implements functions in the Elevator Subsystem, and consists of 6 states:
 * 1) Idle: Elevator has no requests to service, and is waiting for messages from scheduler
 * 2) Accelerating Up: Elevator is still increasing speed; represents a "flexible" time where the elevator can stop
 *    on a dime if a closer floor is needing to be serviced.
 * 3) Accelerating down: Congurent to accelerating up but for the elevator servicing floors downwards.
 * 4) Moving Upwards: Elevator at terminal velocity, travelling to the nearest floor up
 * 5) Moving Downwards: Similar to moving upwards; travelling to the nearest floor down
 * 6) Stop at Floor: Elevator has reached a floor and is waiting for the requested floors to be input
 * 
 * @author Suren Kulasegaram, 101220595; Karran Dhillon 101229275, Abdullah Baseem 101220723
 * @version 1.0 - Project Iter5
 */

#include "../Misc.h"
#include "ElevatorSubSystem.h"
#include <cmath>
#include <assert.h>

// Measurements from iteration 0
#define ACCELERATION (0.187) // m/s^2
#define DEACCELERATION ACCELERATION // same as acceleration
#define TERMINAL_VELOCITY (1.58) // m/s
#define HEIGHT_OF_FLOOR (3.9116)
#define SLEEP_SCALE_FACTOR (1000 / 2)
#define DOOR_OPEN_CLOSE_TIME (5) // seconds

using namespace ElevatorSubSystem;

// Initialize the state (i.e. set to null)
const State * IdleState::__state                = nullptr;	const char * const IdleState::__name         = "Initial";
const State * AccelerateUpwardState::__state    = nullptr;	const char * const AccelerateUpwardState::__name = "AccelerateUpward";
const State * AccelerateDownwardState::__state  = nullptr;	const char * const AccelerateDownwardState::__name  = "AccelerateDownward";
const State * MoveUpwardState::__state          = nullptr;	const char * const MoveUpwardState::__name   = "MoveUpward";
const State * MoveDownwardState::__state        = nullptr;	const char * const MoveDownwardState::__name = "MoveDownward";
const State * StopAtFloorState::__state         = nullptr;	const char * const StopAtFloorState::__name  = "StopatFloor";

// Used for timing the total time to service all passengers in input file
std::chrono::steady_clock::time_point passenger_start_time; // default/constructor value is epoch (which is this class's equivalent to NULL)
std::mutex ElevatorSubSystem::ElevatorSubSystemContext::timer_mtx;

/**
 * Constructor for the ElevatorSubSystemContext class
 * 
 * @param a_message_box reference to the shared MessageBox object shared by all threads
 */
ElevatorSubSystemContext::ElevatorSubSystemContext( MessageBox& a_message_box, int elevatorNumber ) : message_box(a_message_box), elevatorNumber(elevatorNumber),
                                                        state(nullptr),
                                                        current_floor(2), // 2nd floor models ground floor for Dunton Tower
                                                        floorsPendingUp(),
                                                        floorsPendingDown(),
                                                        terminatePending(false),
                                                        transientClosePending(false),
                                                        transientOpenPending(false),
                                                        hardFaultPending(false),
                                                        previousDirection(idle),
                                                        eventTime(0),
                                                        numMovements(0)
{
    state = IdleState::ref(); // set the initial state of elevator to idle
}

/**
 * operator() function that acts as the "main" for the elevator subsystem.
 * 
 * This functor can also be imaged as the IdleState's "do" in the state machine
 * as it will wait till a request is recieved and proceed accordingly
 * 
 * @param name the name of the elevator subsystem
 */
void ElevatorSubSystemContext::operator()( const std::string& name ) {
    bool first_request = true; // for optimizing CS (only check the elevator start time if first time going through)
    while (true)
    {
        if (terminatePending) // scheduler recieved a termination earlier, but will only now service
        {
            std::cout << "Elevator" << std::to_string(elevatorNumber) << ": terminating..." << std::endl;

            // terminate mailman sender thread
            message_t msg;
            msg.send_to = scheduler_subsystem;
            msg.from    = elevator_subsystem;
            msg.type_message = terminate_thread;
            message_box.put_message(msg);
            return;
        }
        // Check if a hard fault needs to be serviced, if so terminate elevator and mailman sender (receiver is already terminated)
        if (hardFaultPending){
            std::cout << "Elevator" << std::to_string(elevatorNumber) << ": HARD FAULT!!! TERMINATING..." << std::endl;
            // terminate mailman sender
            message_t msg;
            msg.send_to = scheduler_subsystem;
            msg.from    = elevator_subsystem;
            msg.type_message = hardFault;
            message_box.put_message(msg);
            return;
        }
        std::cout << "Elevator" << std::to_string(elevatorNumber) << ": idle, waiting for requests..." << std::endl;
        elevator_direction = idle;
        message_t msg = message_box.grab_message(elevator_subsystem); // blocking call

        // First request for elevator subsystem comes in; start timer
        // As multiple threads are in contention, must protect in CS
        if (first_request)
        {
            { // CS START
                std::unique_lock<std::mutex> lock(ElevatorSubSystem::ElevatorSubSystemContext::timer_mtx);
                if (passenger_start_time == std::chrono::steady_clock::time_point{}) // start time not set
                    passenger_start_time = std::chrono::steady_clock::now();
            } // CS END
            first_request = false;
        }
        
        // Process the request:
        // A request is like an "event" in our single process multi-threaded environment.
        // It will invoke a state transition based on the current state and input values
        const State * current = state;
        switch(msg.type_message)
        {
            case moveUp: // scheduler is requesting elevator to move up
                std::cout << "Elevator" << std::to_string(elevatorNumber) << ": received request to move up from floor: " << msg.floor << std::endl;
                state = state->moveUp(*this, msg.floor);
                break;
            case moveDown: // scheduler is requesting elevator to move down
                std::cout << "Elevator" << std::to_string(elevatorNumber) << ": received request to move down from floor: " << msg.floor << std::endl;
                state = state->moveDown(*this, msg.floor);
                break;
            case stayIdle: // stay in the idle state
                break;
            case dropoffAtFloor:
                if (msg.car_button > current_floor)
                    state = state->moveUp(*this, msg.car_button);
                else
                    state = state->moveDown(*this, msg.car_button);
                break;
            case transientFaultClose:
                transientClosePending = true;
                break;
            case transientFaultOpen:
                transientOpenPending = true;
                break;
            case hardFault:
                hardFaultPending = true;
                break;
            case terminate_thread: // scheduler is requesting us to terminate
                terminatePending = true;
                break;
            default: // invalid messages, cannot comprehend.
                std::cout << "Elevator" << std::to_string(elevatorNumber) << ": error -> received an erroneous message (type " << msg.type_message << ")" << std::endl;
                throw std::runtime_error(std::string("Elevator" + std::to_string(elevatorNumber) + ": received an invalid request; terminating..."));
                break;
        };

        // Invoke the "activities" in the state (if a state transition occured)
        // Keep running the activities and therefore, their events/actions
        while (current != state) // i.e. state transition occured
        {
            current = state;
            state = state->doActivity(*this);
            if (typeid(*state) == typeid(IdleState)) break; // when returning back to idle/initial state, quit loop
        }
    }
};

/**
 * Emulates the elevator moving to the nearest floor; dependant on the direction.
 * 
 * As it arrives at the floor, it will notify the scheduler. The scheduler can either:
 * a) add more floors for it to visit on the way.
 * b) specify what floors the incoming user inputted (floor #s inside the elevator)
 *      Note: this assumes the scheduler enforces the user to select a floor > curr_floor if going up
 *            or floor < curr_floor if going down. Otherwise, its appended to set and will "eventually"
 *            be serviced based on when it starts going down.
 */
void ElevatorSubSystemContext::moveFloor()
{
    // calculate how long we must maintain terminal velocity (we assume we have passed acceleration)
    int dest_floor = getNextFloor();
    std::cout << "Elevator" << std::to_string(elevatorNumber) << ": heading to floor " << dest_floor << std::endl;
    if (std::abs(current_floor - dest_floor) <= 1) // we're only 1 floor away
    {
        std::cout << "Elevator" << std::to_string(elevatorNumber) << ": deaccelerating" << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(int(TERMINAL_VELOCITY / DEACCELERATION) * SLEEP_SCALE_FACTOR));
        incrementEventTime(int(TERMINAL_VELOCITY / DEACCELERATION) * SLEEP_SCALE_FACTOR);
    }
    else // plut into a general algorithm based on iteration 1 calculations
    {
        // time at terminal velocity (proportional to the numeber of floors being traversed)
        std::this_thread::sleep_for(std::chrono::milliseconds((std::abs(current_floor - dest_floor) * 
                                    int(HEIGHT_OF_FLOOR / TERMINAL_VELOCITY)) * SLEEP_SCALE_FACTOR));
        incrementEventTime((std::abs(current_floor - dest_floor) * int(HEIGHT_OF_FLOOR / TERMINAL_VELOCITY)) * SLEEP_SCALE_FACTOR);
        // time to deaccelerate
        std::cout << "Elevator" << std::to_string(elevatorNumber) << ": deaccelerating" << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(int(TERMINAL_VELOCITY / DEACCELERATION) * SLEEP_SCALE_FACTOR));
        incrementEventTime(int(TERMINAL_VELOCITY / DEACCELERATION) * SLEEP_SCALE_FACTOR);
    }

    // At this point, we have reached the floor
    current_floor = dest_floor;
    removePendingFloor(current_floor);
}

/**
 * Based on the current floor and direction, will return:
 * if going up, the next largest floor that is pending (relative to current floor)
 * if going down, the next smallest floor that is pending (relative to current floor)
 * 
 * @return the next floor that the Elevator "should" visit; still under discretion of caller to go to this floor.
 *         returns -1 if no floors left to visit.
 */
int ElevatorSubSystemContext::getNextFloor()
{
    if (floorsPendingUp.empty() && floorsPendingDown.empty()) return -1; // no more pending requests

    if (elevator_direction != down)  // if going up (or idle), prioritize floors up
    {
        auto itUp = floorsPendingUp.upper_bound(current_floor); // grabs the next largest floor larger than the current floor
        if (itUp != floorsPendingUp.end())
        {
            elevator_direction = up;
            return *itUp; // grab the nearest floor up
        }
    }
    // no requests to go up, or elevator needs to go down
    auto itDown = floorsPendingDown.lower_bound(current_floor);
    if (itDown != floorsPendingDown.begin())
    {
        --itDown;
        elevator_direction = down;
        return *itDown;
    }
    // no lower floors (i.e. we are going down, but no more request to go down. Means we must go up!)
    auto itUp   = floorsPendingUp.upper_bound(current_floor);
    if (itUp != floorsPendingUp.end())
    {
        elevator_direction = up;
        return *itUp; // grab the nearest floor up
    }
    
    // At this point: no floors larger than current in floorsPendingUp
    // no floors smaller than current in floorsPendingDown
    // Still, there maybe floors smaller than current in floorsPendingUp or
    // floors larger than current in floorsPendingDown
    if (!floorsPendingUp.empty())
    {
        elevator_direction = up; // as we will eventually be going up but must start at lowest floor first
        return *floorsPendingUp.begin(); // go to lowest floor that wants to go up
    }

    if(!floorsPendingDown.empty())
    {
        elevator_direction = down; // we will eventually start going down but must start at highest floor first
        return *prev(floorsPendingDown.end()); // grab the highest floor that wants to go down
    }
    return -1; // redundant. should NEVER reach this return
}

/**
 * Working in unison with the getNextFloor() method, will remove the floor from the set.
 * This signals that the floor has been visted and is thus, no longer pending.
 * 
 * @param floor the floor to be removed from the pending list
 * 
 * @return returns true if the removal was successfull (i.e. floor is in the set), returns false otherwise 
 */
bool ElevatorSubSystemContext::removePendingFloor(int floor)
{
    auto itUp = floorsPendingUp.find(floor);
    auto itDown = floorsPendingDown.find(floor);
    if (itUp != floorsPendingUp.end() && elevator_direction == up) // found the floor
    {
        floorsPendingUp.erase(itUp);
        return true;
    }
    if (itDown != floorsPendingDown.end() && elevator_direction == down)
    {
        floorsPendingDown.erase(itDown);
        return true;
    }

    return false;
}

/**
 * While the elevator is sleeping, scheduler thread may have
 * asynchronously put several messages in the elevator queue.
 * Quickly process all of them before continuing.
*/
void ElevatorSubSystemContext::grabAllMessages()
{
    message_t msg;
    while (true)
    {
        msg = message_box.grab_message(elevator_subsystem, true /*non_blocking*/);
        if (msg.send_to == invalid_subsystem) // demarks no more messages in queue
            break;
    
#if DEBUG // directive only set true in unittest/
        std::cout << "Processing request; floor = " << msg.floor << "; curr_direction = " << elevator_direction << " floor_button = " << msg.floor_button << std::endl;
#endif

        if (msg.type_message == moveUp || msg.type_message == moveDown)
        {
            addToPendingFloors(msg.floor, msg.floor_button);
        }
        else if (msg.type_message == terminate_thread)
            terminatePending = true; // once all requests serviced (i.e. no messages, this will be invoked)
        else if (msg.type_message == transientFaultOpen) // elevator doors are stuck closed, cannot open, wait 3 seconds to fix
            transientOpenPending = true;
        else if (msg.type_message == transientFaultClose) // elevator doors are stuck open, cannot close, wait 3 seconds to fix
            transientClosePending = true;
        else if (msg.type_message == hardFault) // hard fault, terminate this elevator thread
            hardFaultPending = true;
        // if the user just wants to be dropped off and direction of travel does not matter
        // add to the fastest queue that will get them to that floor
        // This is used when someone is in the elevator and hits a floor
        else if (msg.type_message == dropoffAtFloor)
            addToPendingFloors(msg.car_button, idle); // please see addToPendingFloors() for behaviour of idle button
    }
}

void ElevatorSubSystemContext::closeDoors()
{
    if (transientClosePending){
        // Send transient fault to GUI
        message_t msg;
        msg.send_to = gui_subsystem;
        msg.from = elevator_subsystem;
        msg.type_message = transientFaultClose;
        msg.elevator_num = elevatorNumber;
        std::vector<uint8_t> data(sizeof(message_t));
        DatagramSocket sendSocket; // dynamically allocated socket
        DatagramPacket sendPacket(data, data.size(), InetAddress::getGUIHost(), GUI_PORT);
        Mailman mailman(9045, message_box, elevator_subsystem);
        mailman.convertToPacket(msg, sendPacket);
        try
        {
            sendSocket.send(sendPacket);
        } catch (const std::runtime_error& e) {
            std::cerr << e.what();
            exit(1);
        }

        std::cout << "Elevator" << std::to_string(elevatorNumber) << ": Doors cannot close...Waiting 5 seconds to resolve..." << std::endl;
        for (int i = 5; i >= 1; --i) {
            std::cout << i << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        incrementEventTime(5);
        std::cout << "Elevator" << std::to_string(elevatorNumber) << ": Doors closed, resuming operation!" << std::endl;
        transientClosePending = false;
    }
    else{
        std::this_thread::sleep_for(std::chrono::milliseconds(DOOR_OPEN_CLOSE_TIME * SLEEP_SCALE_FACTOR)); // based on the iteration 0 measurements (time to unload; 1/2 to close)
        incrementEventTime(DOOR_OPEN_CLOSE_TIME * SLEEP_SCALE_FACTOR);
    }
}

void ElevatorSubSystemContext::openDoors()
{
    if (transientOpenPending){
        // Send transient fault to GUI
        message_t msg;
        msg.send_to = gui_subsystem;
        msg.from = elevator_subsystem;
        msg.type_message = transientFaultOpen;
        msg.elevator_num = elevatorNumber;
        std::vector<uint8_t> data(sizeof(message_t));
        DatagramSocket sendSocket; // dynamically allocated socket
        DatagramPacket sendPacket(data, data.size(), InetAddress::getGUIHost(), GUI_PORT);
        Mailman mailman(9046, message_box, elevator_subsystem);
        mailman.convertToPacket(msg, sendPacket);
        try
        {
            sendSocket.send(sendPacket);
        } catch (const std::runtime_error& e) {
            std::cerr << e.what();
            exit(1);
        }

        std::cout << "Elevator" << std::to_string(elevatorNumber) << ": Doors cannot open...Waiting 5 seconds to resolve..." << std::endl;
        for (int i = 5; i >= 1; --i) {
            std::cout << i << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        incrementEventTime(5);
        std::cout << "Elevator" << std::to_string(elevatorNumber) << ": Doors open, resuming operation!" << std::endl;
        transientOpenPending = false;
    }
    else{
        std::this_thread::sleep_for(std::chrono::milliseconds(DOOR_OPEN_CLOSE_TIME * SLEEP_SCALE_FACTOR)); // based on iteration 0 measurements (time to unload; 1/2 to open)
        incrementEventTime(DOOR_OPEN_CLOSE_TIME * SLEEP_SCALE_FACTOR);
    }
}

/*************************************************/
/** Idle State Event Implementations */

/**
 * When in the Idle state and the "MoveUp" event is invoked (this is like an event coming in from the Scheduler)
 * 
 * @param context reference to the ElevatorSubSystemContext object
 * @param floor   the floor that the elevator should move to
 * 
 * @return the next state that is transitioned to.
 */
const State * IdleState::moveUp(ElevatorSubSystemContext &context, int floor) const
{
    // Actions on the state transition (exit/)
    context.setElevatorDirection(up);

    if (context.getFloor() == floor) 
        return StopAtFloorState::ref(); // already at the floor, just open the doors

    
    std::cout << "Elevator" << std::to_string(context.getElevatorNumber()) << ": closing doors" << std::endl;
    context.closeDoors(); // close the doors 

    context.addToPendingFloors(floor, up);

    message_t msg;
    msg.send_to      = scheduler_subsystem;
    msg.from         = elevator_subsystem;
    msg.floor        = context.getFloor();
    msg.type_message = (floor < context.getFloor() ? departingFloorDown : departingFloorUp);
    msg.elevator_num = context.getElevatorNumber();
    context.getMessageBox()->put_message(msg);

    if (floor < context.getFloor()) 
        return AccelerateDownwardState::ref();

    return AccelerateUpwardState::ref(); // new state to transition to
}

/**
 * When in the Idle state and the "MoveDown" event is invoked (this is like an event coming in from the Scheduler)
 * 
 * @param context reference to the ElevatorSubSystemContext object
 * @param floor   the floor that the elevator should move to
 * 
 * @return the next state that is transitioned to.
 */
const State * IdleState::moveDown(ElevatorSubSystemContext &context, int floor) const
{    
    // actions on the state transtion (exit/)
    context.setElevatorDirection(down);

    if (context.getFloor() == floor) 
        return StopAtFloorState::ref(); // already at the floor, just open the doors

    // actions on event transition
    std::cout << "Elevator" << std::to_string(context.getElevatorNumber()) << ": closing doors" << std::endl;
    context.closeDoors(); // close the doors

    context.addToPendingFloors(floor, down);

    message_t msg;
    msg.send_to      = scheduler_subsystem;
    msg.from         = elevator_subsystem;
    msg.floor        = context.getFloor();
    msg.type_message = (floor > context.getFloor() ? departingFloorUp : departingFloorDown);
    msg.elevator_num = context.getElevatorNumber();
    context.getMessageBox()->put_message(msg);

    // transition to new state
    if (floor > context.getFloor())
        return AccelerateUpwardState::ref();
    return AccelerateDownwardState::ref(); // new state
}

/*************************************************/
/** AccelerateUpwardState Event Implementations */

/**
 * Perform the acceleration. During this time period, the Elevator can be interrupted
 * to stop at another floor. Its a brief window of time where the system can still service
 * another request and not neglect it, thus preventing starvation.
 * 
 * @param context reference to the ElevatorSubsystemContext object
 * 
 * @return the next state that is transitioned to.
 */
const State * AccelerateUpwardState::doActivity(ElevatorSubSystemContext &context) const
{
    std::cout << "Elevator" << std::to_string(context.getElevatorNumber()) << ": moving up!" << std::endl;

    // Increment the number of movements
    // for statistical purposes
    context.incrementNumMovements();
    context.setPreviousDirection(up);

    // using kinematic equation:
    const int time_accelerating = TERMINAL_VELOCITY / ACCELERATION; // units = seconds (truncate as we can only sleep an integer time)

    // to emulate this acceleration time:
    std::cout << "Elevator" << std::to_string(context.getElevatorNumber()) << ": accelerating!" << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(time_accelerating * SLEEP_SCALE_FACTOR));
    context.incrementEventTime(time_accelerating * SLEEP_SCALE_FACTOR);

    // quickly check if scheduler has told us about any floors on the way
    context.grabAllMessages();
    return MoveUpwardState::ref();
}

/**
 * If, while in the AccelerateUpwardState, the Elevator requests to moveDown (which is not possible),
 * accept the request, but service at later time (as we are going up!)
 * 
 * @param context reference to the ElevatorSubSystemContext object
 * @param floor   the floor that the elevator should move to
 * 
 * @return the next state that is transitioned to.
 */
const State * AccelerateUpwardState::moveDown(ElevatorSubSystemContext &context, int floor) const
{
    // Already moving upwards, therefore, to service, it must wait till we start going down
    // add to list, eventually this floor will be serviced.
    context.addToPendingFloors(floor, down);
    return this; // still keep going up
}

/*************************************************/
/** AccelerateDownwardState Event Implementations */

/**
 * Perform the acceleration. During this time period, the Elevator can be interrupted
 * to stop at another floor. Its a brief window of time where the system can still service
 * another request and not neglect it, thus starving the floor.
 * 
 * @param context reference to the ElevatorSubsystemContext object
 * 
 * @return the new state to transition to.
 */
const State * AccelerateDownwardState::doActivity(ElevatorSubSystemContext &context) const
{
    std::cout << "Elevator" << std::to_string(context.getElevatorNumber()) << ": moving down!" << std::endl;

    // Increment the number of movements
    context.incrementNumMovements();
    context.setPreviousDirection(down);

    // using kinematic equation:
    const int time_accelerating = TERMINAL_VELOCITY / ACCELERATION; // units = seconds (truncate as we can only sleep an integer time)

    // to emulate this acceleration time:
    std::cout << "Elevator" << std::to_string(context.getElevatorNumber()) << ": accelerating!" << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(time_accelerating * SLEEP_SCALE_FACTOR));
    context.incrementEventTime(time_accelerating * SLEEP_SCALE_FACTOR);

    // quickly check if scheduler has told us any operations
    context.grabAllMessages();
    return MoveDownwardState::ref();
}

/**
 * If, while in the AccelerateDownwardState, the Elevator requests to moveUp (which is not possible),
 * accept the request, but service at later time (as we are going down!)
 * 
 * @param context reference to the ElevatorSubSystemContext object
 * @param floor   the floor that the elevator should move to
 * 
 * @return the next state that is transitioned to.
 */
const State * AccelerateDownwardState::moveUp(ElevatorSubSystemContext &context, int floor) const
{
    // Already moving down, therefore, to service, it must wait till we start going down
    // add to list, eventually this floor will be serviced.
    context.addToPendingFloors(floor, up);
    return this; // still keep going up
}

/*************************************************/
/** MoveUpwardState Event Implementations */

/**
 * When in the MoveUpwardState, the do/ activities will:
 * 1) Move to the desired floor (i.e. next smallest floor that is larger than the current floor)
 *      1.1) This will also implement the desired sleeps to emulate the movement
 * 2) Transitions to the StopAtFloorState
 * 
 * @param context reference to the ElevatorSubSystemContext object
 * 
 * @return the next state that is transitioned to.
 */
const State * MoveUpwardState::doActivity(ElevatorSubSystemContext &context) const
{
    std::cout << "Elevator" << std::to_string(context.getElevatorNumber()) << ": reached terminal velocity" << std::endl;
    // Move upwards
    context.moveFloor(); // emulate the elevator moving up to the floor (will sleep the thread)

    // once we've reached the floor -> transition states
    return StopAtFloorState::ref();
}

/**
 * If, while in the MoveUpwardState, the Elevator requests to moveDown (which is not possible),
 * accept the request, but service at later time (as we are going up!)
 * 
 * @param context reference to the ElevatorSubSystemContext object
 * @param floor   the floor that the elevator should move to
 * 
 * @return the next state that is transitioned to.
 */
const State * MoveUpwardState::moveDown(ElevatorSubSystemContext &context, int floor) const
{
    // Already moving upwards, therefore, to service, it must wait till we start going down
    // add to list, eventually this floor will be serviced.
    context.addToPendingFloors(floor, down);
    return this; // still keep going up
}

/*************************************************/
/** MoveDownwardState Event Implementations */

/**
 * When in the MoveDownwardState, the do/ activities will:
 * 1) Move to the desired floor (i.e. next smallest floor that is smaller than the current floor)
 *      1.1) This will also implement the desired sleeps for movement
 * 2) Transitions to the StopAtFloorState
 * 
 * @param context reference to the ElevatorSubSystemContext object
 * 
 * @return the next state that is transitioned to.
 */
const State * MoveDownwardState::doActivity(ElevatorSubSystemContext &context) const
{
    std::cout << "Elevator" << std::to_string(context.getElevatorNumber()) << ": reached terminal velocity" << std::endl;
    // Move downwards
    context.moveFloor(); // emulate the elevator moving up to the floor (will sleep the thread)

    // once we've reached the floor -> transition states
    return StopAtFloorState::ref();
}

/**
 * If, while in the MoveDownwardState, the Elevator requests to moveUp (which is not possible),
 * accept the request, but service at later time (as we are going up!)
 * 
 * @param context reference to the ElevatorSubSystemContext object
 * @param floor   the floor that the elevator should move to
 * 
 * @return the next state that is transitioned to.
 */
const State * MoveDownwardState::moveUp(ElevatorSubSystemContext &context, int floor) const
{
    // Already moving downwards, therefore, to service, it must wait till we start going up
    // add to list, eventually this floor will be serviced.
    context.addToPendingFloors(floor, up);
    return this; // still keep going up
}

/*************************************************/
/** StopAtFloorState Event Implementations */

/**
 * When in the StopAtFloorState, the do/ activities will:
 * 1) Open the doors
 * 2) Wait for the user to hit buttons in the elevator (i.e. wait for the scheduler to send to us)
 *      2.1) Note, we MUST expect a response from scheduler
 * 3) Calculate the next floor to traverse
 * 4) Move to the next floor!
 *      4.4) If there is no more pending floors, go back to idle
 * 
 * @param context reference to the ElevatorSubSystemContext object
 * 
 * @return the next state that is transitioned to.
 */
const State * StopAtFloorState::doActivity(ElevatorSubSystemContext &context) const
{
    if (context.gethardFaultPending()){
        std::cout << "Elevator" << std::to_string(context.getElevatorNumber()) << ": Could not reach floor: " << context.getFloor() << std::endl;
        return IdleState::ref(); // go back to idle straight away and terminate
    }
    std::cout << "Elevator" << std::to_string(context.getElevatorNumber()) << ": stopped at floor: " << context.getFloor() << std::endl;
    std::cout << "Elevator" << std::to_string(context.getElevatorNumber()) << ": opening doors" << std::endl;

    // notify scheduler that we have reached a floor
    message_t schedulerMsg;
    schedulerMsg.from         = elevator_subsystem;
    schedulerMsg.send_to      = scheduler_subsystem;
    schedulerMsg.floor        = context.getFloor();
    schedulerMsg.type_message = arrivedAtFloor;
    schedulerMsg.elevator_num = context.getElevatorNumber();
    context.getMessageBox()->put_message(schedulerMsg);

    // If plan was to go down to this floor with INTENTION to service up requests
    // or vice versa: elevator goes up to this floor with INTENTION to service down requests
    // notify elevator that its going to switch directions so let people in elevator going
    // other way through
    if (context.getDirection() != context.getPreviousDirection())
    {
        schedulerMsg.type_message = switchDirection;
        context.getMessageBox()->put_message(schedulerMsg);
    }

    context.openDoors();

    // scheduler should send what floors have been pressed
    // Using iteration 0's calculations, give time for users to load in and press buttons
    std::this_thread::sleep_for(std::chrono::milliseconds(int(DOOR_OPEN_CLOSE_TIME) * 1000));
    context.grabAllMessages();

    // time to start up
    std::cout << "Elevator" << std::to_string(context.getElevatorNumber()) << ": closing doors" << std::endl;
    context.closeDoors();

    // Figure out the direction we need to go.
    // This is dependant on the inputted floor (user selects in elevator)
    // and the other previous requests from users that align with the direction
    // Elevator employs an internal algorithm to determine what floor should be next; -1 indicates no requests (go idle)
    int nextFloor = context.getNextFloor();

    message_t msg;
    msg.send_to      = scheduler_subsystem;
    msg.from         = elevator_subsystem;
    msg.floor        = context.getFloor();
    msg.elevator_num = context.getElevatorNumber();

    if (nextFloor > 0)
    {
        if (nextFloor > context.getFloor())
        {
            if (context.getPreviousDirection() != up) // elevator went to pickup passenger at max but is going down now
            {
                msg.type_message = switchDirection;
                context.getMessageBox()->put_message(msg);
                std::this_thread::sleep_for(std::chrono::milliseconds(int(DOOR_OPEN_CLOSE_TIME) * 1000)); // open doors again
                context.grabAllMessages();
            }

            // notify scheduler we're going up
            // switch direction; let scheduler populate more requests
            // as our intention is to pickup people going down, even though we are currently going up (more effecient) 
            else if (context.getDirection() == down)
            {
                msg.type_message = switchDirection;
                context.getMessageBox()->put_message(msg);
                std::this_thread::sleep_for(std::chrono::milliseconds(int(DOOR_OPEN_CLOSE_TIME) * 1000)); // open doors again
                context.grabAllMessages();
            }

            msg.type_message = departingFloorUp;
            context.getMessageBox()->put_message(msg);
            return AccelerateUpwardState::ref();
        }

        // Edge case
        // guranteed to switch direction at min/max
        if (context.getFloor() == 22 || context.getFloor() == 1)
        {
            msg.type_message = switchDirection;
            context.getMessageBox()->put_message(msg);
            std::this_thread::sleep_for(std::chrono::milliseconds(int(DOOR_OPEN_CLOSE_TIME) * 1000)); // open doors again
            context.grabAllMessages();
        }
        // notify scheduler we're going down
        else if (context.getPreviousDirection() != down) // elevator went to pickup a passenger at the min floor and is going up now
        {
            msg.type_message = switchDirection; // tells elevator 
            context.getMessageBox()->put_message(msg);
            std::this_thread::sleep_for(std::chrono::milliseconds(int(DOOR_OPEN_CLOSE_TIME) * 1000)); // open doors again
            context.grabAllMessages();
        }

        // switch direction; let scheduler populate more requests
        // as our intention is to pickup people going up, even though we are currently going down (more effecient) 
        else if (context.getDirection() == up) // switch direction; let scheduler populate more requests
        {
            msg.type_message = switchDirection;
            context.getMessageBox()->put_message(msg);
            std::this_thread::sleep_for(std::chrono::milliseconds(int(DOOR_OPEN_CLOSE_TIME) * 1000)); // open doors again
            context.grabAllMessages();
        }
        msg.type_message = departingFloorDown;
        context.getMessageBox()->put_message(msg);
        return AccelerateDownwardState::ref();
    }

    msg.type_message = switchDirection;
    context.getMessageBox()->put_message(msg);
    return IdleState::ref(); // no floors to traverse, go back to staying idle
}
