/**
 * Mailman.cpp
 * 
 * Implements the "Mailman" class responsible for sending a receiving packets on a given port.
 * 
 * This helps abstract the UDP transactions that each subsystem must make. It minimizes the code
 * change for iteration 3 whereby they must communicate over UDP (asynchronously) and as independant
 * processes
*/

#include "Mailman.h"
#include <algorithm>

/**
 * Thread responsible for receiving packets on the given port.
 * Will perform the following steps:
 * 1) Block until a packet is received (and send an ack back)
 * 2) Convert the packet to a message_t struct
 * 3) Put the message_t struct into the incoming queue for the subsystem thread. Reflow to 1)
*/
void Mailman::startReceive()
{
    std::cout << "Mailman (receive): idle, waiting for requests..." << std::endl;
    while (true)
    {
#if DEBUG
        std::cout << "Mailman (receive): waiting for a message" << std::endl;
#endif

        std::vector<uint8_t> in(sizeof(message_t));
		DatagramPacket receivePacket(in, in.size(), InetAddress::getLocalHost());
        try
        {
            receiveSocket.receive(receivePacket); // block until packet received
        } catch(const std::runtime_error& e)
        {
            std::cerr << e.what();
            exit(1);
        }

        message_t msg = convertToMessage(receivePacket);

#if DEBUG
        std::cout << "Mailman (receive): received a message: message_to = " << msg.send_to << " message_from = " << 
                    msg.from << " type_message = " << msg.type_message << std::endl;
#endif

        if (msg.send_to != subSystem) // receieved a message not intended for me
            throw std::runtime_error("Received a packet not destined for me!");

        message_box.put_message(msg);

        if ((msg.type_message == terminate_thread && subSystem != gui_subsystem) || (msg.type_message == hardFault && subSystem != gui_subsystem))
        {
            std::cout << "Mailman (receive): terminating..." << std::endl;
            return;
        }
        // Gui will send its own terminate message to itself after it receives terminates from all other sub systems
        if (msg.type_message == terminate_gui){
            std::cout << "Mailman (receive): terminating..." << std::endl;
            return;
        }
    }
}

/**
 * Thread responsible for sending packets enqueued for transmission.
 * Will perform the following steps:
 * 1) block on MessageBox::grab_message (i.e. till the subsystem wants to send a message)
 * 2) convert the message_t struct to a packet
 * 3) send packet off a dynamically created socket. Wait for an ack. Reflow to 1)
*/
void Mailman::startSend()
{
    std::cout << "Mailman (send): idle, waiting for requests..." << std::endl;
    while(true)
    {
        // Block until any outgoing message is found (i.e. messages not in the mailman receive queue)
        message_t msg = message_box.grab_message(subSystem, false, any, true /*is_mailman*/);

        // Forward message:
        int forward_port = 0;
        bool duplicate = true;
        in_addr_t foward_address;
        switch (msg.send_to)
        {
            case elevator_subsystem:
                forward_port = BASE_ELEVATOR_PORT + (msg.elevator_num - 1);
                foward_address = InetAddress::getElevatorHost();
                if (msg.type_message == hardFault || msg.type_message == transientFaultClose || msg.type_message == transientFaultOpen)
                    duplicate = false; // "technically" gui will not find out about this message
                break;
            case floor_subsystem:
                forward_port = BASE_FLOOR_PORT + (msg.floor - 1);
                foward_address = InetAddress::getFloorHost();
                break;
            case scheduler_subsystem:
                if (msg.from == elevator_subsystem)
                    forward_port = SCHEDULER_W_ELEVATOR_PORT;
                else
                    forward_port = SCHEDULER_W_FLOOR_PORT;
                foward_address = InetAddress::getSchedulerHost();
                break;
            case gui_subsystem:
                forward_port = GUI_PORT;
                foward_address = InetAddress::getGUIHost();
                duplicate = false;
                break;
            default:
                throw std::runtime_error("Invalid subsystem for the mailman!");
        }
        if (msg.from == scheduler_subsystem) duplicate = false; // scheduler requests not multicasted to GUI
        std::vector<uint8_t> data(sizeof(message_t));
        DatagramPacket sendPacket(data, data.size(), foward_address, forward_port);
        convertToPacket(msg, sendPacket);

#if DEBUG
        std::cout << "Mailman (send): sending message: size of packet: " << sendPacket.getLength() << " bytes" << std::endl;
#endif

        if (msg.type_message == hardFault && subSystem == elevator_subsystem) // if hardFault, terminate but don't pass message to scheduler
        {
            std::cout << "Mailman (send): terminating..." << std::endl;
            return;
        }

        DatagramSocket sendSocket; // dynamically allocated socket
        try
        {
            sendSocket.send(sendPacket);
        } catch (const std::runtime_error& e) {
			std::cerr << e.what();
			exit(1);
		}

        // resend packet to gui if not from gui subsystem
        if(duplicate){
            msg.send_to = gui_subsystem;
            DatagramPacket sendPacket(data, data.size(), InetAddress::getGUIHost(), GUI_PORT);
            convertToPacket(msg, sendPacket);
            try
            {
                sendSocket.send(sendPacket);
            } catch (const std::runtime_error& e) {
                std::cerr << e.what();
                exit(1);
            }
        }

        if (msg.type_message == terminate_thread && subSystem != gui_subsystem)
        {
            std::cout << "Mailman (send): terminating..." << std::endl;
            return;
        }

        // terminate message for gui
        if (msg.type_message == terminate_gui){
            std::cout << "Mailman (send): terminating..." << std::endl;
            return;
        }
    }
}

/**
 * Converts a datagram packet to a message_t struct
 * 
 * @param packet reference to the packet to be converted
 * 
 * @return message_t struct
*/
message_t Mailman::convertToMessage(DatagramPacket &packet) const
{
    message_t msg = {};
    if (packet.getLength() < sizeof(msg))
        throw std::runtime_error("Packet is too small to convert to a message_t struct!");

    std::memcpy(&msg, packet.getData(), sizeof(message_t));
    return msg;
}

/**
 * convert a message_t struct to an array of bytes
 * 
 * @param msg_struct reference to the message_t to be converted
 * @param pkt reference to the datagram packet to store the message
*/
void Mailman::convertToPacket(message_t &msg_struct, DatagramPacket &pkt) const
{
    if (pkt.getLength() < sizeof(message_t))
        throw std::runtime_error("Packet is not large enough to host a message_t struct");

    std::memcpy(pkt.getData(), &msg_struct, sizeof(message_t));

#if 0 // uncomment for more debug logs
    std::cout << "Mailman::convertToPacket [DEBUG]" << std::endl;
    std::cout << "To host: " << pkt.getAddressAsString() << std::endl;
    std::cout << "Destination host port: " << pkt.getPort() << std::endl;
    int len = pkt.getLength();
    std::cout << "Length (in bytes): " << len << std::endl;
    std::cout << "Containing (in Bytes): ";
    std::for_each(pkt.begin(), pkt.begin() + len, [](auto &byte) {printf("0x%2.2X ", byte);});
    std::cout << std::endl;
#endif
}