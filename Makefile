# Compiles all of the C++ code for the deliverable
# C++14 is used to access some <algorithm> functions
CXX = g++ -std=c++14 -Wall
CC  = $(CXX)

DSTS = Elevator Floor SchedulerSubSystem Gui
OBJECTS = ElevatorSubSystem/ElevatorSubSystem.o ElevatorSubSystem/ElevatorSubSystemMain.o FloorSubSystem/FloorSubSystem.o FloorSubSystem/FloorSubSystemMain.o Scheduler/Scheduler.o Scheduler/SchedulerMain.o MessageBox/MessageBox.o Mailman/Mailman.o GuiSubSystem/GuiSubSystem.o GuiSubSystem/GuiSubSystemMain.o

# Dependancies for each subsystem
ELEVATOR_OBJECTS  = ElevatorSubSystem/ElevatorSubSystemMain.o ElevatorSubSystem/ElevatorSubSystem.o MessageBox/MessageBox.o Mailman/Mailman.o
FLOOR_OBJECTS     = FloorSubSystem/FloorSubSystemMain.o FloorSubSystem/FloorSubSystem.o MessageBox/MessageBox.o Mailman/Mailman.o
SCHEDULER_OBJECTS = Scheduler/SchedulerMain.o Scheduler/Scheduler.o MessageBox/MessageBox.o Mailman/Mailman.o
GUI_OBJECTS		  = GuiSubSystem/GuiSubSystemMain.o GuiSubSystem/GuiSubSystem.o MessageBox/MessageBox.o Mailman/Mailman.o

all: $(DSTS)

clean:
	rm $(DSTS) ${OBJECTS}

Elevator: ${ELEVATOR_OBJECTS}
	${CC} -o Elevator ${ELEVATOR_OBJECTS}

Floor: ${FLOOR_OBJECTS}
	${CC} -o Floor ${FLOOR_OBJECTS}

SchedulerSubSystem: ${SCHEDULER_OBJECTS}
	${CC} -o SchedulerSubSystem ${SCHEDULER_OBJECTS}

Gui: ${GUI_OBJECTS}
	${CC} -o Gui ${GUI_OBJECTS}

# Compile target for each subsystem
MessageBox.o: MessageBox/MessageBox.cpp MessageBox/MessageBox.h
Scheduler.o: Scheduler/Scheduler.cpp Scheduler/Scheduler.h
Mailman.o: Mailman/Mailman.cpp Mailman/Mailman.h

ElevatorSubSystem.o: ElevatorSubSystem/ElevatorSubSystem.cpp ElevatorSubSystem/ElevatorSubSystem.h Mailman/Mailman.h
ElevatorSubSystemMain.o:  ElevatorSubSystem/ElevatorSubSystemMain.cpp ElevatorSubSystem/ElevatorSubSystem.cpp

FloorSubSystem.o: FloorSubSystem/FloorSubSystem.cpp FloorSubSystem/FloorSubSystem.h
FloorSubSystemMain.o: FloorSubSystem/FloorSubSystemMain.cpp FloorSubSystem/FloorSubSystem.h

Scheduler.o: Scheduler/Scheduler.cpp Scheduler/Scheduler.h
SchedulerMain.o: Scheduler/SchedulerMain.cpp Scheduler/Scheduler.h

GUI.o: GuiSubSystem/GuiSubSystem.cpp GuiSubSystem/GuiSubSystem.h
GUIMain.o: GuiSubSystem/GuiSubSystemMain.cpp GuiSubSystem/GuiSubSystem.h