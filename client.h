// Author: Adam Taha
// File: client.h
// description: Defines shared connection state, enums, and base client data used by both TCP and UDP implementations.

#ifndef CLIENT_H
#define CLIENT_H

#include <iostream>
#include <string>
#include <unistd.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <csignal>
#include <thread>

enum class ConnectionState {
    START,
    AUTH,
    OPEN,
    ERROR,
    END,
};

enum class MessageType {
    CONFIRM = 0x00,
    REPLY = 0x01,
    AUTH = 0x02,
    JOIN = 0x03,
    MSG = 0x04,
    BYE = 0xFF,
    ERROR = 0xFE,
    UNKNOWN
};

class Connection {
    public:
        ConnectionState connectionState;
        std::string username;
        std::string displayName;
        std::string channel;
        std::string serverHostname;
    };

class Client {
    public:
        std::unique_ptr<Connection> conn;
        std::mutex replyMutex;
        MessageType waitingOnReplyType = MessageType::UNKNOWN;
        std::condition_variable authResponseCondition;
        std::thread incomingTraffic;
        int sock;
};

#endif // CLIENT_H
