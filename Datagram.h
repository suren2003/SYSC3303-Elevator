/**
 * Helper classes modelled on the Java versions for interfacing to the internet.
 * 
 * @author Greg Franks
 * @version 1.0
 */

#pragma once

#include <vector>
#include <exception>
#include <cstring>
#include <sys/errno.h>
#include <sys/types.h> 
#include <sys/socket.h> 
#include <arpa/inet.h> 
#include <netinet/in.h> 
#include <string>
#include <stdexcept>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <unistd.h>
#include <sstream>
#include <fstream> 

class InetAddress
{
public:
    // Change the following based on each computer's local IP (before the NAT)
    static in_addr_t getLocalHost()     { return inet_addr( "127.0.0.1" ); }
    static in_addr_t getFloorHost()     { return floorHost; }
    static in_addr_t getSchedulerHost() { return schedulerHost; }
    static in_addr_t getElevatorHost()  { return elevatorHost; }
    static in_addr_t getGUIHost()       { return guiHost; }

    static void populateIP(const std::string& filePath)
    {
        std::ifstream file(filePath); // Open file
        if (!file.is_open()) {
            std::cerr << "Error opening file!" << std::endl;
            throw std::runtime_error("Cannot open the file " + filePath  + " for populating the IP addresses!");
        }

        std::string line;

        // Loop through the file line by line
        while (std::getline(file, line)) {
            std::istringstream ss(line);
            std::string subsystemStr, ipStr;

            std::getline(ss, subsystemStr, ',');
            std::getline(ss, ipStr, ',');
            
            if (subsystemStr.compare("Floor") == 0)
                floorHost = inet_addr(ipStr.c_str());
            else if (subsystemStr.compare("Elevator") == 0)
                elevatorHost = inet_addr(ipStr.c_str());
            else if (subsystemStr.compare("Scheduler") == 0)
                schedulerHost = inet_addr(ipStr.c_str());
            else if (subsystemStr.compare("Gui") == 0)
                guiHost = inet_addr(ipStr.c_str());
            else
                throw std::runtime_error("invalid entry in the file: " + filePath);
        }
    }

    static in_addr_t floorHost;
    static in_addr_t elevatorHost;
    static in_addr_t schedulerHost;
    static in_addr_t guiHost;
};


class DatagramPacket {
public:
    DatagramPacket( std::vector<uint8_t>& data, size_t length, in_addr_t address=INADDR_ANY, in_port_t port=0 ) : _data(data) {
	_address.sin_family = AF_INET; 
	_address.sin_port = port;
	_address.sin_addr.s_addr = address;
	_length = std::min( data.size(), length );	// Take smaller value.
    }

    void * getData() const { return const_cast<void *>(static_cast<const void *>(_data.data())); }
    size_t getLength() const { return _length; }
    void setLength( size_t length ) { _length = std::min( length, _data.size() ); }
    in_addr_t getAddress() { return _address.sin_addr.s_addr; }
    in_port_t getPort() { return _address.sin_port; }
    std::string getAddressAsString() const { return std::string( inet_ntoa( _address.sin_addr ) ); }

    struct sockaddr* address() { return reinterpret_cast<sockaddr*>(&_address); }
    std::vector<uint8_t>::const_iterator begin() const { return _data.begin(); }
    std::vector<uint8_t>::const_iterator end() const { return _data.end(); }

private:
    std::vector<uint8_t>& _data;	/* Don't copy data passed in constructor */
    size_t _length;
    struct sockaddr_in _address;
};

// Creating socket file descriptor
class DatagramSocket {
public:
    DatagramSocket() : socket_fd(socket(AF_INET, SOCK_DGRAM, 0)) {
        if ( socket_fd < 0 ) {
            throw std::runtime_error( std::string("socket creation failed: ") + strerror(errno) );
        }
    }

    /*
     * Open a socket and bind to a specific port.  The socket is attached to all interfaces.
     */
    
    DatagramSocket(in_port_t port) : socket_fd(socket(AF_INET, SOCK_DGRAM, 0)) {
        if ( socket_fd < 0 ) {
            throw std::runtime_error( std::string("socket creation failed: ") + strerror(errno) );
        }

        struct sockaddr_in address;
        memset(&address, 0, sizeof(address)); 
        
        address.sin_family = AF_INET; 
        address.sin_port = port; 
        address.sin_addr.s_addr = INADDR_ANY;		/* Bind to all local interfaces */

        if ( bind(socket_fd, (const struct sockaddr *)&address, sizeof(address) ) < 0 ) {
            throw std::runtime_error( std::string("socket bind failed") + strerror(errno) );
        }
        
    }
    
    ~DatagramSocket() {
        close( socket_fd );
    }

    ssize_t send( DatagramPacket& packet ) {
        ssize_t sent = sendto( socket_fd, packet.getData(), packet.getLength(), 0, packet.address(), sizeof(*packet.address()) );
        if ( sent == -1 ) {
            throw std::runtime_error( std::string("sendto failed: ") + strerror(errno) );
        }
        return sent;
    }

    /**
     * Sends a datagram and waits for an acknowledgement.
     * 
     * Acknowledgement is denoted by the first byte in the message being a 0xFF
     * 
     * @param packet reference to the datagram packet to be sent
     * 
     * @return size of the message sent
    */
    ssize_t sendAndAck( DatagramPacket& packet )
    {
        ssize_t sent = sendto( socket_fd, packet.getData(), packet.getLength(), 0, packet.address(), sizeof(*packet.address()) );
        if ( sent == -1 ) {
            throw std::runtime_error( std::string("sendAndAck failed: ") + strerror(errno) );
        }
        
        std::vector<uint8_t> in(100);
        DatagramPacket receivePacket(in, in.size());
        receive(receivePacket); // blocks until its received
        if ((receivePacket.getLength() != 1) || (*(receivePacket.begin()) != 0xFF))
            throw std::runtime_error( std::string("sendAndAck failed on acknowledgement: ") + strerror(errno));

        return sent;
    }
    
    void receive( DatagramPacket& packet ) {
        socklen_t len = sizeof(*packet.address());
        int received = recvfrom(socket_fd, packet.getData(), MAXLINE, MSG_WAITALL, packet.address(), &len);
        if ( received < 0 ) {
            throw std::runtime_error( std::string("recvfrom failed: ") + strerror(errno) );
        }
        packet.setLength(received);
    }

    /**
     * Receives a datagram packet and sends an acknowledgement.
     * 
     * @param packet reference to DatagramPacket to store the received packet
    */
    void receiveAndAck( DatagramPacket& packet )
    {
        socklen_t len = sizeof(*packet.address());
        int received = recvfrom(socket_fd, packet.getData(), MAXLINE, MSG_WAITALL, packet.address(), &len);
        if ( received < 0 ) {
            throw std::runtime_error( std::string("recvfrom failed: ") + strerror(errno) );
        }
        packet.setLength(received);

        std::vector<uint8_t> ackMsg;
        ackMsg.push_back(0xFF);

        DatagramPacket ackPacket(ackMsg, ackMsg.size(), packet.getAddress(), packet.getPort());
        send(ackPacket);
    }

    int getPort()
    {
        struct sockaddr_in sin;
        socklen_t len = sizeof(sin);
        if (getsockname(socket_fd, reinterpret_cast<struct sockaddr *>(&sin), &len) == -1)
        {
            throw std::runtime_error( std::string("getPort failed: ") + strerror(errno) );
        }
        return sin.sin_port;
    }
    
private:
    int socket_fd;
    static const size_t MAXLINE=1024;
};