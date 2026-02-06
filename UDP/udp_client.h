// Author: Adam Taha
// File: UDP/udp_client.h
// description: Declares UDP client data structures, protocol APIs, and message creation/parsing interfaces.

#ifndef UDP_CLIENT_H
#define UDP_CLIENT_H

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

namespace udpclient {
    enum class Sender{
        CLIENT,
        SERVER
    };

    class Message {
    public:
        uint16_t messageId;
        std::vector<uint8_t> content;
        MessageType type;
        Sender sender;
        bool confirmed = false;
        std::chrono::time_point<std::chrono::system_clock> sentTime;
        uint8_t retries = 0;
    };

    class WaitingOnReply {
    public:
        uint16_t messageId;
        bool confirmed;
        MessageType type;
    };

    class UdpClient : private Client{
    private:
        struct sockaddr_in server_addr;
        struct sockaddr_in auth_addr;
        std::vector <Message> sentMessageVector;
        std::vector <Message> receivedMessageVector;
        WaitingOnReply waitingOn;
        uint16_t messageCounter = 0;
        uint16_t timeout;
        uint8_t retries;
    
    public:
        UdpClient(
            const std::string& server_hostname,
            uint16_t server_port,
            uint16_t timeout,
            uint8_t retries
        );

        void run();
        ~UdpClient();
        void shutdownGracefully(bool sendBye = true);

        void inputLoop();
        void processCommand(std::string command);
        bool waitForConfirm(uint16_t messageId);
        Message getSentMessage(uint16_t messageId);

        void sendData(std::vector<uint8_t> data);
        void sendMessage(std::string message);
        void sendConfirm(uint16_t refMessageId);
        int processAuth(std::string username, std::string secret, std::string displayName);
        int processJoin(std::string channel);
        void processError(std::string error);

        void listenServerMessages(int sock);
        void processServerMessage(std::vector<uint8_t> raw_message);
        bool wasMessageAlreadyReceived(uint16_t messageId);

        void onConfirmReceived(uint16_t messageId);
        void onReplyReceived(uint16_t messageId, uint8_t result, uint16_t refMessageId, std::vector<uint8_t> content);
        void onMsgReceived(uint16_t messageId, std::string displayName, std::vector<uint8_t> content);
        void onErrorReceived(uint16_t messageId, std::string displayName, std::vector<uint8_t> content);


        std::vector<uint8_t> createConfirmMessage(uint16_t refMessageId);
        std::vector<uint8_t> createReplyMessage(uint16_t messageId, 
            bool success, 
            uint16_t refMessageId, 
            const std::string& content);
        std::vector<uint8_t> createAuthMessage(uint16_t messageId, 
            const std::string& username, 
            const std::string& displayName, 
            const std::string& secret);
        std::vector<uint8_t> createJoinMessage(uint16_t messageId, 
            const std::string& channelId, 
            const std::string& displayName);
        std::vector<uint8_t> createMsgMessage(uint16_t messageId, 
            const std::string& displayName, 
            const std::string& content);
        std::vector<uint8_t> createErrMessage(uint16_t messageId, 
            const std::string& displayName, 
            const std::string& content);
        std::vector<uint8_t> createByeMessage(uint16_t messageId);
    };
}
#endif // UDP_CLIENT_H
