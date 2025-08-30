# Compiles all of the C++ unit testing code

CXX = g++ -std=c++14 -Wall -DDEBUG
CC  = $(CXX)

DSTS = MessageBoxTest SchedulerTest ElevatorSubSystemTest FloorSubSystemTest MailmanTest GuiSubSystemTest

# Uncomment line below and delete line above after all subs are ready (for iter 2):
# DSTS = FloorSubsystem ElevatorSubsystem Scheduler

all: $(DSTS)

clean:
	rm $(DSTS)

MessageBoxTest: MessageBoxTest.cpp ../MessageBox/MessageBox.cpp
SchedulerTest: SchedulerTest.cpp ../Scheduler/Scheduler.cpp ../MessageBox/MessageBox.cpp ../Mailman/Mailman.cpp
ElevatorSubSystemTest: ElevatorSubSystemTest.cpp ../ElevatorSubSystem/ElevatorSubSystem.cpp ../MessageBox/MessageBox.cpp ../Mailman/Mailman.cpp
FloorSubSystemTest: FloorSubSystemTest.cpp ../FloorSubSystem/FloorSubSystem.cpp ../MessageBox/MessageBox.cpp ../Mailman/Mailman.cpp
MailmanTest: MailmanTest.cpp ../Mailman/Mailman.cpp ../Mailman/Mailman.h ../MessageBox/MessageBox.cpp
GuiSubSystemTest: GuiSubSystemTest.cpp ../GuiSubSystem/GuiSubSystem.cpp ../MessageBox/MessageBox.cpp ../MessageBox/MessageBox.h