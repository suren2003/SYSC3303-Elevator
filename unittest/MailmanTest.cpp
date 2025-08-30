/**
 * This unit testing file will test the Mainman.cpp
 * file to ensure the functions and its capabilities are
 * working as expected. the "assert.h" library will be used.
 * 
 * @author Karran Dhillon, 101229275
 * @version 1.0 - Project Iter3
 */

#include <assert.h>
#include "../Mailman/Mailman.h"
#include "../Datagram.h"
#include <algorithm>

#define MAILMAN_RECEIVE_PORT ELEVATOR_1_PORT

// static variable initilization
in_addr_t InetAddress::elevatorHost  = inet_addr("127.0.0.1");
in_addr_t InetAddress::schedulerHost = inet_addr("127.0.0.1");
in_addr_t InetAddress::guiHost       = inet_addr("127.0.0.1");
in_addr_t InetAddress::floorHost     = inet_addr("127.0.0.1");

int main(int argc, char ** argv)
{
    MessageBox msg_box;
    Mailman mailman(MAILMAN_RECEIVE_PORT, msg_box, elevator_subsystem);

    std::cout << "MailmanTest: Testing the MessageBox class" << std::endl;
    std::cout << "MailmanTest: For reference: sizeof(message_t) = " << sizeof(message_t) 
              << " sizeof(subsystem) = " << sizeof(subsystem)
    << std::endl;

    // thread for receiving packets
    std::thread mailman_receive(&Mailman::startReceive, &mailman);
    
    // thread for sending packets
    std::thread mailman_send(&Mailman::startSend, &mailman);

    DatagramSocket sendSocket;
    message_t msg;

    // Allow the thread some time to start
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));

    // Test 1: test that it can receieve a packet and parse properly. (i.e. test mailman receive)
    // message receieved should be on the elevator_subsystem queue
    std::cout << "MailmanTest: test 1" << std::endl;
    msg.send_to = elevator_subsystem;
    msg.from = scheduler_subsystem;
    msg.type_message = moveUp;

    std::vector<uint8_t> data(sizeof(message_t));
    DatagramPacket sendPacket(data, data.size(), InetAddress::getLocalHost(), MAILMAN_RECEIVE_PORT);

    mailman.convertToPacket(msg, sendPacket);
    sendSocket.send(sendPacket);

    message_t msgFromBox = msg_box.grab_message(elevator_subsystem); // message should appear here
    assert(msg.send_to == msgFromBox.send_to);
    assert(msg.from == msgFromBox.from);
    assert(msg.type_message == msgFromBox.type_message);
    std::cout << "MailmanTest: test 1 passed!" << std::endl;

    // Test 2: test that it can send a packet (i.e. test mailman send)
    std::cout << "MailmanTest: test 2" << std::endl;
    msg.send_to = scheduler_subsystem;
    msg.from    = elevator_subsystem;
    msg.type_message = arrivedAtFloor;

    // packet will be sent to the scheduler, expect to receive there
    DatagramSocket socket(SCHEDULER_W_ELEVATOR_PORT);

    msg_box.put_message(msg);
    socket.receive(sendPacket);
    message_t receieveMsg = mailman.convertToMessage(sendPacket);
    assert(sendPacket.getLength() == sizeof(message_t));
    assert(receieveMsg.send_to == msg.send_to);
    assert(receieveMsg.from == msg.from);
    assert(receieveMsg.type_message == msg.type_message);
    std::cout << "MailmanTest: test 2 passed!" << std::endl;

    std::this_thread::sleep_for(std::chrono::milliseconds(1000)); 

    // terminate mailman threads
    // terminate receiver
    std::cout << "MailmanTest: terminating threads" << std::endl;
    msg.send_to = elevator_subsystem;
    msg.from    = scheduler_subsystem;
    msg.type_message = terminate_thread;

    std::vector<uint8_t> in(sizeof(message_t));
    DatagramPacket terminatePacket(in, in.size(), InetAddress::getLocalHost(), MAILMAN_RECEIVE_PORT);
    mailman.convertToPacket(msg, terminatePacket);
    sendSocket.send(terminatePacket);

    // terminate sender
    msg.send_to = scheduler_subsystem;
    msg.from    = elevator_subsystem;
    msg.type_message = terminate_thread;
    msg_box.put_message(msg);
    socket.receive(sendPacket); // otherwise, MailmanSend will wait on the ack

    mailman_receive.join();
    mailman_send.join();

    std::cout << "MailmanTest: all tests passed!" << std::endl;
}