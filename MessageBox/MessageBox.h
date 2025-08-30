// Header file for the MessageBox class
#ifndef __MESSAGE_BOX_H__
#define __MESSAGE_BOX_H__

#include "../Misc.h"

#define NUM_SUBSYSTEMS 4

class MessageBox
{
private:
    std::array<std::deque<message_t>, NUM_SUBSYSTEMS> msg_queue; // an array of deques, for each subsystem
    std::mutex mtx;
    std::condition_variable cv;
    std::array<unsigned int, NUM_SUBSYSTEMS> num_pending = {0}; // number of pending messages for a given subsystem

public:
    bool put_message(message_t &msg);
    message_t grab_message(subsystem to, bool non_blocking=false, message_type msg_type=any, bool is_mailman=false);
    std::string enum_to_string(subsystem s);
};

#endif // #define __MESSAGE_BOX_H__