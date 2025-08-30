/**
 * The MessageBox class is responsible for exchanging
 * information/messages between the Elevator, Floor, and
 * Scheduler Process/Threads. Similar concept to assignment 1
 * with the Box and Producer-Consumer Threads is employed whereby
 * the Box is used for inter-thread communication.
 * 
 * As the project evolves, and each subsystem becomes independant processes,
 * a UDP/LAN solution will be employed.
 * 
 * @author Karran Dhillon, 101229275
 * @version 1.0 - Project Iter2
 */

#include "../Misc.h"
#include <algorithm>

using namespace std;

/**
 * Puts a message of type message_t onto the message queue for the respective
 * subsystems to read
 * 
 * @param msg passed by reference, the message_t struct to be delivered to another subsystem
 * 
 * @return return true if the message was successfully placed, false otherwise
 */
bool MessageBox::put_message(message_t &msg)
{
    // Minor error checking on the message
    if (msg.send_to == invalid_subsystem) {
        std::cout << "Invalid subsystem selected for message" << std::endl;
        return false;
    }
    if (msg.type_message == 0) {
        std::cout << "Invalid message type selected" << std::endl;
        return false; // must specify the type of message
    }

    std::unique_lock<std::mutex> lock(mtx); // lock the mutex (will release when lock goes out of scope)
    // No condition variables to check if it can produce (since vector is like an unbounded buffer)

    msg_queue[msg.send_to].push_back(msg); // add to back of their queue
    num_pending[msg.send_to]++;
    cv.notify_all();
    return true;
}

/**
 * In similar fashion to the put, grab a message destined to a given subsystem
 * 
 * @param to           enum of the subsystem for which the message should be destined to (for mailman, represents what their subsystem they're a part of)
 * @param non_blocking if there is no message for the system, return right away instead of waiting. Default is blocking
 * @param msg_type     type of message that should be found in the queue. Optional argument. Default is FIFO
 * @param is_mailman   only set to true if the caller is a mailman sender thread. Will grab any message not in their subsytem queue.
 * 
 * @return the message_t struct describing the message between subsystems
 */
message_t MessageBox::grab_message(subsystem to, bool non_blocking, message_type msg_type, bool is_mailman)
{
    std::unique_lock<std::mutex> lock(mtx);
    if (non_blocking)
    {
        if(!num_pending[to])
        {
            message_t msg; msg.send_to = invalid_subsystem;
            return msg; // return inv
        }
    }

    if (is_mailman) // mailman will wait for next message on any outgoing queues
    {
        switch(to)
        {
            case elevator_subsystem:  while(!num_pending[floor_subsystem]    && !num_pending[scheduler_subsystem]) cv.wait(lock); break;
            case floor_subsystem:     while(!num_pending[elevator_subsystem] && !num_pending[scheduler_subsystem]) cv.wait(lock); break;
            case scheduler_subsystem: while(!num_pending[elevator_subsystem] && !num_pending[floor_subsystem])     cv.wait(lock); break;
            case gui_subsystem:       while(!num_pending[gui_subsystem])                                           cv.wait(lock); break;
            default:                  throw std::runtime_error("Invalid 'to' parameter selected with is_mailman set to true!");
        }
    }
    else
        while (!num_pending[to]) cv.wait(lock); // no pending messages to subsystem, block and wait

    // If caller wants to retreive a specifc message
    message_t msg;
    msg.send_to = invalid_subsystem;
    if (msg_type != any)
    {
        for (auto it = msg_queue[to].begin(); it != msg_queue[to].end(); ++it)
        {
            if ((*it).type_message == msg_type)
            {
                msg = *it;
                num_pending[to]--;
                msg_queue[to].erase(it);
                break;
            }
        }
        return msg;
    }

    subsystem queue_remove;
    if (is_mailman)
    {
        // grab message from any non-mailman queue
        if (num_pending[elevator_subsystem] && to != elevator_subsystem)
            queue_remove = elevator_subsystem;
        else if (num_pending[floor_subsystem] && to != floor_subsystem)
            queue_remove = floor_subsystem;
        else if (num_pending[gui_subsystem] && to == gui_subsystem) // only gui mailman can access its own queue
            queue_remove = gui_subsystem;
        else
            queue_remove = scheduler_subsystem;
    }
    else
        queue_remove = to;

    // Grab from the queue in LIFO fashion
    num_pending[queue_remove]--;
    msg = msg_queue[queue_remove][0]; // grab first msg in the FIFO queue
    msg_queue[queue_remove].pop_front();
    return msg; 
}

/**
 * Converts the enum subsystem to a string for printing
 * 
 * @param s the enum subsystem to convert to a string
 * 
 * @return the string representation of the enum subsystem
 */
string MessageBox::enum_to_string(subsystem s)
{
    switch (s)
    {
    case floor_subsystem:
        return "Floor Subsystem";
    case elevator_subsystem:
        return "Elevator Subsystem";
    case scheduler_subsystem:
        return "Scheduler Subsystem";
    default:
        return "Invalid Subsystem";
    }
}


