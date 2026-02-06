// Author: Adam Taha
// File: TCP/tcp_client.h
// description: Declares the TCP client class interface, command handlers, and server message processing methods.

#ifndef TCP_CLIENT_H
#define TCP_CLIENT_H

#include <iostream>
#include <queue>
#include <thread>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <cstring>
#include <unistd.h>
#include <sstream>
#include <vector>
#include <memory>
#include <condition_variable>
#include <mutex>
#include <regex>
#include <csignal>
#include "../validators/validators.h"
#include "../client.h"

namespace tcpclient {
    class TcpClient : private Client{

    public:
        TcpClient(const std::string& server_hostname, uint16_t server_port);
        void run();
        ~TcpClient();
        void shutdownGracefully(bool sendBye = true);

        void inputLoop();
        void sendMessage(std::string message);
        void processCommand(std::string command);

        int processAuth(std::string username, std::string secret, std::string displayName);
        int processJoin(std::string channel);
        void processError(std::string error);
        

        void listenServerMessages(int sock);
        void processServerMessage(std::string message);

        void onReplyReceived(const std::string& response);
        void onMsgReceived(const std::string& response);
        void onErrorReceived(const std::string& response);
        void onByeReceived(const std::string& response);
    };
}
#endif // TCP_CLIENT_H
