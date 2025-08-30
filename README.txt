SYSC 3303 B2G8 Iteration 5 README

@author Karran Dhillon 101229275
@version 1.0 - Project Iter5

Description:
This iteration added capacity limits and a new subsystem for the lobby concierge. Using a 
predefined limit for the number of passengers onboard, the scheduler + floor can dynamically
determine current capacity and request the up/down button be re-pressed (i.e. repeat their request).
A new subsystem, GuiSubSystem, has been added. It organizes all the verbose output across the three subsystems
to provide meaningful, sequential, and colour-coded print statements to the lobby concierge.

A new type of message has been added: reRequestElevator: it is signalled by the Scheduler to the Floor indicating its at capacity and must
resend the request to go up or down. The floor will sleep for an predefined time and re-send the request.

Measurements have been stitched into the elevator subsystem to grab total time of execution and time for events.
Please see the attached documentation in ~/Document/ for more information. These measurements are reflected in the Diagrams/ElevatorTimingDiagram.png as well.

The order of execution of the program for Iteration 5 is as follows (described in Diagrams/SequenceDiagram.png):
    1.  All 4 subsystems are started (in separate terminals, SchedulerSubSystem and ElevatorSubSystem must be started before the FloorSubSystem)
    2.  FloorSubSystem reads instructions from a csv file and sends requests to Scheduler via its sender mailmen (These requests are sent based on the included timestamp in the csv file)
    3.  Scheduler receives a request from FloorSubSystem through its respective receiver mailman
    4.  Scheduler determines which elevator is most optimal to handle the request, and determines the elevator movement needed and sends the request to the chosen elevator
    5.  Elevator moves in appropriate direction to arrive at requested floor
    6.  Elevator notifies Scheduler as it arrives at the destination floor
    7.  Scheduler passes notification to the floor that the passenger is picked up at
    8.  Scheduler requests drop off of passenger to the elevator that just picked up
    9.  Elevator stops at the requested floor to unload passengers
    10. Once the FloorSubSystem has issued all requests, it sends a terminate message to the Scheduler, and then terminate itself
    11. Once the Scheduler knows that all the elevators have serviced all the requests in the system, it will send a terminate message to the elevators and terminate itself
    12. Once the ElevatorSubSystem receives the terminating message from the Scheduler, it terminates all the elevators
    13. Concurrently, the Gui is updating the interface with important messages like: elevator X arrived at floor, X passengers picked up, etc.

File Details:
    - README.txt: Text file to describe the project, list the files, show setup instructions, and outline contributions
    - Misc.h: Header file containing shared structures and variables for each class
    - Makefile: Makefile to compile the program, will generate the "Elevator", "Floor", "SchedulerSubSystem", and "Gui" executables
    - data.csv: Dummy data to test current iteration of the project
    - machine_ip.txt: local ip addresses (before NAT) for where each subsystem is being hosted. If all on same: 127.0.0.1
    - Diagrams folder:
        - ClassDiagram.drawio: drawio file for the class diagram of the project
        - ClassDiagram.png: Image of the class diagram
        - ElevatorStateMachineDiagram.drawio: drawio file for the Elevator FSM
        - ElevatorStateMachineDiagram.png: Image of the Elevator FSM
        - SchedulerStateMachineDiagram.drawio: drawio file for the Scheduler FSM
        - SchedulerStateMachineDiagram.png: Image of the Scheduler FSM
        - SequenceDiagram.drawio: drawio file for the sequence diagram of the project
        - SequenceDiagram.png: Image of the sequence diagram
        - HardFaultTimingDiagram.drawio: drawio file for the hard fault diagram
        - HardFaultTimingDiagram.png: Image of the timing diagram for the hard fault scenario
        - TransientFaultTimingDiagram.drawio: drawio file for the transient fault diagram
        - TransientFualtTimingDiagram.png: Image of the timing diagram for the transient fault scenario
        - ElevatorTimingDiagram.png: drawio file for the elevator diagram
        - ElevatorTimingDiagram.png: Image of the the timining diagram with time based on iter 5 measurements
        - HardFaultSequenceDiagram.drawio: drawio file for the hard fault diagram
        - HardFaultSequenceDiagram.png: Image of the sequencing for the hard fault error scenario
        - TransientFaultSequenceDiagram.drawio: drawio file for the transient fault diagram
        - TransientFaultSequenceDiagram.png: Image of the sequencing for the transient fault error scenario
    - ElevatorSubsystem folder:
        - ElevatorSubsystem.cpp: File implementing the functionality of the ElevatorSubsystem class and it's ensuing State classes
        - ElevatorSubsystemMain.cpp: File that creates and starts the ElevatorSubSystem
        - ElevatorSubsystem.h: Header file containing the definition of the ElevatorSubsystem class and it's ensuing State classes
    - FloorSubSystem folder:
        - FloorSubSystem.cpp: File implementing the functionality of the FloorSubSystem class
        - FloorSubsystemMain.cpp: File that creates and starts the FloorSubSystem
        - FloorSubSystem.h: Header file containing the definition of the FloorSubSystem class
    - Mailman folder:
        - Mailman.cpp: File implementing the functionality of the Mailman class
        - Mailman.h: Header file containing the definition of the Mailman class
    - MessageBox folder:
        - MessageBox.cpp: File implementing the functionality of the MessageBox class
        - MessageBox.h: Header file containing the definition of the MessageBox class
    - Scheduler folder:
        - Scheduler.cpp: File implementing the functionality of the Scheduler class and it's ensuing State classes
        - SchedulerMain.cpp: File that creates and starts the SchedulerSubSystem
        - Scheduler.h: Header file containing the definition of the Scheduler class and it's ensuing State classes
    - unittest folder:
        - Makefile: Makefile to compile all unit tests together for simple testing, generating an executable for each one
        - ElevatorSubsystemTest.cpp: File to test ElevatorSubsystem.cpp
        - FloorSubSystemTest.cpp: File to test FloorSubSystem.cpp
        - MessageBoxTest.cpp: File to test MessageBox.cpp
        - SchedulerTest.cpp: File to test Scheduler.cpp
        - MailmanTest.cpp: File to test Mailman.cpp
    - Documents folder:
        - SYSC3303_Iteration5_MeasurementResults.pdf: summarizes the measurement statistics taken during the 5th iteration
    - GuiSubSystem folder:
        - GuiSubSystem.cpp: File implementing the functionality of the GUI used by the lobby concierge
        - GuiSubSystemMain.cpp: File that creates and starts the GuiSubSystem
        - GuiSubSystem.h: Header file containing the definition of the GuiSubSystem class

Set-up Instructions:
Run the following commands to compile the main code and unit tests:
    - How to generate the main processes:
        - In the root directory of the project, run the following on the command line:
            make
        - This will generate 4 executable files for each subsystem
        - Run the following on the command line to start the program (Ensure the ./Floor is ran last):
            ./Elevator ./SchedulerSubSystem ./Gui ./Floor
    - Unit Testing
        - Navigate to the unittest folder (~/unittest/)
        - Run the following on the command line:
            make
        - This will create 6 executables: ./MessageBoxTest, ./ElevatorSubSystemTest, ./SchedulerTest, ./FloorSubsystemTest, ./MailmanTest ./GuiSubSystemTest
        - Each of these executables unit test the respective classes (as provided in Diagrams/ClassDiagram.png)
        - Run any of the 6 executables to test that respective class:
            ex:
                ./MessageBoxTest
    - To clean up the object files and executables just run "make clean" in the respective root and unittest/ folders
    - The project is submitted precompiled which may not work as it was generated on an Ubuntu AArch64 CPU using g++.
      You may need to run a 'make clean' then 'make' before continuing
    - To run the system across up to 4 different machines, modify the machine_ip.txt accordingly. 

Contribution Breakdwon (for iter 5):
    - Abdullah Baseem, 101220723:   GuiSubSystem/*, unittest/GuiSubSystemTest.cpp, Diagrams/ClassDiagram*
    - Suren Kulasegaram, 101220595: FloorSubSystem/*, unittest/FloorSubSystemTest.cpp
    - Connor Quinlan, 101236956:    Scheduler/.*, unittest/SchedulerTest.cpp
    - Karran Dhillon, 101229275:    ElevatorSubSystem/*, README.md, Diagrams/MeasuredTimingDiagrams*, Documents/*
    - George Papoutsis, 101235880:  Scheduler/.*, unittest/SchedulerTest.cpp

Contribution Breakdwon (for iter 4):
    - Abdullah Baseem, 101220723:   ElevatorSubSystem/*, unittest/ElevatorSubsystemTest.cpp
    - Suren Kulasegaram, 101220595: FloorSubSystem/*, unittest/FloorSubSystemTest.cpp
    - Connor Quinlan, 101236956:    Scheduler/.*, unittest/Scheduler.cpp, integration between the three subsystems
    - Karran Dhillon, 101229275:    Diagrams/TimingDiagram*, README.txt, integration between the three subsystems
    - George Papoutsis, 101235880:  Scheduler/.*, unittest/Scheduler.cpp, integration between the three subsystems

Contribution Breakdown (for iter 3):
    - Abdullah Baseem, 101220723:   ElevatorSubSystem/*, unittest/ElevatorSubsystemTest.cpp, Diagrams/ClassDiagram*
    - Suren Kulasegaram, 101220595: FloorSubSystem/*, unittest/FloorSubSystemTest.cpp, Diagrams/SequenceDiagram*
    - Connor Quinlan, 101236956:    README.txt, Scheduler/.*, unittest/Scheduler.cpp, synchronization between the three subsystems
    - Karran Dhillon, 101229275:    Mailman/.*, ElevatorSubSystem/*, Diagrams/ElevatorStateMachineDiagram*, Diagrams/SchedulerStateMachineDiagram*
    - George Papoutsis, 101235880:  README.txt, Scheduler/.*, unittest/Scheduler.cpp, synchronization between the three subsystems

Contribution Breakdown (for iter 2):
    - Abdullah Baseem, 101220723:   FloorSubSystem/*, unittest/ElevatorSubsystemTest.cpp, unittest/FloorSubSystemTest.cpp
    - Suren Kulasegaram, 101220595: README.txt, Diagrams/ClassDiagram*, Diagrams/SequenceDiagram*
    - Connor Quinlan, 101236956:    Scheduler/.*, unittest/Scheduler.cpp, synchronization between the three threads
    - Karran Dhillon, 101229275:    ElevatorSubSystem/*, Diagrams/ElevatorStateMachineDiagram*, Diagrams/SchedulerStateMachineDiagram*
    - George Papoutsis, 101235880:  Scheduler/.*, unittest/Scheduler.cpp, synchronization between the three threads         

Contribution Breakdown (for iter 1):
    - Abdullah Baseem, 101220723:    Diagrams/.*, README.txt
    - Suren Kulasegaram, 101220595: ElevatorSubsystem/.*, unittest/ElevatorSubsystemTest.cpp
    - Connor Quinlan, 101236956:    FloorSubSystem/.*, unittest/FloorSubSystem.cpp
    - Karran Dhillon, 101229275:    MessageBox/.*, unittest/MessageBox.cpp, unittest/Makefile, Makefile
    - George Papoutsis, 101235880:  Scheduler/.*, unittest/Scheduler.cpp, Main.cpp, Misc.h, data.csv