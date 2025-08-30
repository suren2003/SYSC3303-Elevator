#ifndef __SCHEDULER_H__
#define __SCHEDULER_H__

#include "../Misc.h"
#include "../Mailman/Mailman.h"
#include "../Datagram.h"
#include <set>
#include <vector>

namespace Scheduler
{
    enum elevator_status
    {
        elevator_idle_status,
        elevator_moving_up_status,
        elevator_moving_down_status
    };

    typedef struct request {
        int pickupFloor;
        int dropOffFloor;
        int status; // before pickup = 0, after pickup = 1
    } request_t;

    typedef struct timer {
        int last_time;
        int elevator_timers[4];
    } timer_t;

    // Forward declarations
    class State;

    class SchedulerContext
    {
    private:
        MessageBox &message_box; // reference to message box
        const State *states[4];  // array of current states of the fsms, state-pattern design
        int elevator_floors[4];  // array of current floors that the elevators are on
        std::vector<request_t> requests[4]; // Array of Vectors containing all the requests in the system
        bool isFaulted[4]; // array of booleans to track which elevators have faulted

        void printReceivedRequest(message_t msg); // Function to print message details

    public:
        // constructor
        SchedulerContext(MessageBox &a_message_box);

        int getFloor(int elevator_num) { return elevator_floors[elevator_num - 1]; }              // getter for the current floor
        void setFloor(int floor, int elevator_num) { elevator_floors[elevator_num - 1] = floor; } // setter for the current floor
        MessageBox *getMessageBox() { return &message_box; }                                      // getter for the message box reference
        elevator_status getElevatorStatus(int elevator_num);

        // Internal functions used for managing requests, pickups, and dropoffs
        void moveUpFunc(message_t msg);
        void moveDownFunc(message_t msg);
        void pickupAll(message_t msg);
        void pickupUp(message_t msg);
        void pickupDown(message_t msg);
        void dropOff(message_t msg);
        void detectFaults(timer_t* timers);
        void createFault(int elevator_num);

        // main function for the scheduler
        void operator()(const std::string &name);
    };

    /******************************************************************** */

    // Defines the abstract State class for each State in the scheduler
    class State
    {
    public:
        // virtual functions impose abstraction by forcing the child classes
        // (concrete classes) to overload/implement the function
        virtual const State *arrivedAtFloor(SchedulerContext &context, message_t msg) const
        {
            std::cout << "Scheduler: invalid arrival!" << std::endl;
            return this;
        };
        virtual const State *departedUpward(SchedulerContext &context, message_t msg) const
        {
            std::cout << "Scheduler: invalid departure!" << std::endl;
            return this;
        };
        virtual const State *departedDownward(SchedulerContext &context, message_t msg) const
        {
            std::cout << "Scheduler: invalid departure!" << std::endl;
            return this;
        };
    };
/******************************************************************** */

// Define the Concrete States
// X = name of the state
// Y = method declarations for state (the ones being overloaded as imposed by the abstract class)
#define DefineState(X, Y)                                    \
    class X : public State                                   \
    {                                                        \
    private:                                                 \
        X() {}                                               \
                                                             \
    public:                                                  \
        static const State *ref()                            \
        {                                                    \
            if (__state == nullptr)                          \
            {                                                \
                __state = new X;                             \
            }                                                \
            return __state;                                  \
        }                                                    \
        const char *const getName() const { return __name; } \
    Y                                                        \
                                                             \
        private : static const State *__state;               \
        static const char *const __name;                     \
    };
    // States as described in the Scheduler FSM
    DefineState(IdleState,
                const State *departedUpward(SchedulerContext &context, message_t msg) const;
                const State *departedDownward(SchedulerContext &context, message_t msg) const;)
        DefineState(ElevatorMovingUp,
                    const State *arrivedAtFloor(SchedulerContext &context, message_t msg) const;)
            DefineState(ElevatorMovingDown,
                        const State *arrivedAtFloor(SchedulerContext &context, message_t msg) const;)
}; // using namespace Scheduler
#endif // #define __SCHEDULER_H__