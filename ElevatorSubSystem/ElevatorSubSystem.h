#ifndef __ELEVATOR_SUB_SYSTEM_H__
#define __ELEVATOR_SUB_SYSTEM_H__

#include "../Misc.h"
#include "../Mailman/Mailman.h"
#include <set>

namespace ElevatorSubSystem
{
    // Forward declerations
    class State;

    // Represent the context class (the object that will change based on the current state)
    class ElevatorSubSystemContext
    {
    private:
        MessageBox& message_box;          // reference to the shared message box
        int elevatorNumber;               // multi-elevator mechanism
        const State *state;               // current state in the fsm, state-pattern design
        button_status elevator_direction; // current direction of the elevator
        int current_floor;                // current floor the elevator is on
        std::set<int> floorsPendingUp;    // floors that still need to be visited (while going up)
        std::set<int> floorsPendingDown;  // floors that still need to be visited (while going down)
        bool terminatePending;
        bool transientClosePending;       // transient fault when doors cannot close
        bool transientOpenPending;        // transient fault when doors cannot open
        bool hardFaultPending;
        button_status previousDirection;
        int eventTime;
        int numMovements;                // total movements done; incremented every moveUp/moveDown
        static std::mutex timer_mtx;

    public:
        // constructor
        ElevatorSubSystemContext( MessageBox& a_message_box , int elevatorNumber );

        // "main" for the elevator itself
        void operator()( const std::string& name );

        // getters/setters
        button_status getDirection() const { return elevator_direction; }
        void setElevatorDirection(button_status dir) {elevator_direction = dir; }
        int getElevatorNumber() { return elevatorNumber; }
        int getFloor() { return current_floor; }
        MessageBox * getMessageBox() { return &message_box; }
        bool gethardFaultPending() { return hardFaultPending; }
        void incrementNumMovements() { numMovements++; };
        int getNumMovements() { return numMovements; }
        void setPreviousDirection(button_status dir) { previousDirection = dir; }
        int getPreviousDirection() { return previousDirection; }
        void incrementEventTime(int time ) { eventTime += time; }
        float getMeanEventTime() { return eventTime / numMovements; }

        void addToPendingFloors(int floor, button_status dir)
        {
            if (floor < 1) return; // invalid floor
            if (dir == up) // user presed button and intends to go up
                floorsPendingUp.insert(floor);
            else if (dir == down) // user presed button and intends to go down
                floorsPendingDown.insert(floor);
            else
            {
                if (floor > current_floor)
                    floorsPendingUp.insert(floor);
                else
                    floorsPendingDown.insert(floor);
            }
        }
        int getNextFloor(); // based on the curreent elevator direction
        bool removePendingFloor(int floor); // reached this floor, remove from the pending requests

        // Internal "actions"/activities to be invoked by the FSM
        void moveFloor();
        void closeDoors();
        void openDoors();

        // helper functions
        void grabAllMessages();
    };

    /******************************************************************** */

    // Defines the abstract State class for each State in the elevator
    class State {
        public:
        // virtual functions impose abstraction by forcing the child classes
        // (concrete classes) to overload/implement the function
        virtual const State * moveUp           ( ElevatorSubSystemContext& context, int floor) const { if (context.getDirection() != up) std::cout << "Elevator: invalid transition up!" << std::endl; return this; };
        virtual const State * moveDown         ( ElevatorSubSystemContext& context, int floor) const { if (context.getDirection() != down) std::cout << "Elevator: invalid transition down!" << std::endl; return this;};
        virtual const State * doActivity       ( ElevatorSubSystemContext& context) const { return this;};
    };

    /******************************************************************** */

    // Define the Concrete States
    // X = name of the state
    // Y = method declerations for state (the ones being overloaded as imposed by the abstract class)
    #define DefineState(X,Y) class X : public State {\
    private:\
	X() {}\
	\
    public:\
	static const State * ref() {\
	    if ( __state == nullptr ) {\
		__state = new X;\
	    }\
	    return __state;\
	}\
	const char * const getName() const { return __name; }\
	Y\
\
    private:\
	static const State * __state;\
	static const char * const __name;\
    };
    // States as described in the Elevator FSM
    DefineState(IdleState,
		        const State * moveUp  ( ElevatorSubSystemContext& context, int floor ) const;
                const State * moveDown( ElevatorSubSystemContext& context, int floor) const;)
    DefineState(AccelerateUpwardState,
                const State * doActivity ( ElevatorSubSystemContext& context ) const;
                const State * moveDown   ( ElevatorSubSystemContext& context, int floor) const;)
    DefineState(AccelerateDownwardState,
                const State * doActivity ( ElevatorSubSystemContext& context ) const; 
                const State * moveUp     ( ElevatorSubSystemContext& context, int floor) const;)
    DefineState(MoveUpwardState,
                const State * doActivity ( ElevatorSubSystemContext& context ) const;
                const State * moveDown   ( ElevatorSubSystemContext& context, int floor) const;)
    DefineState(MoveDownwardState,
                const State * doActivity ( ElevatorSubSystemContext& context ) const;
                const State * moveUp     ( ElevatorSubSystemContext& context, int floor) const; )
    DefineState(StopAtFloorState,
                const State * doActivity ( ElevatorSubSystemContext& context ) const; )  

}; // using namespace ElevatorSubSystem
#endif // #define __ELEVATOR_SUB_SYSTEM_H__