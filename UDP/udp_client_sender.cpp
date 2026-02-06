// Author: Adam Taha
// File: UDP/udp_client_sender.cpp
// description: Handles input commands and sending logic for UDP messages, including confirm waits and retries.

#include "udp_client.h"

namespace udpclient{

    void UdpClient::inputLoop(){
        while (true) {
            std::string message;
            if (!std::getline(std::cin, message)) {
                if (std::cin.eof()) {
                    shutdownGracefully();
                    break;
                } else {
                    std::cerr << "ERR: Failed to read input." << std::endl;
                    continue;
                }
            }

            // check for cli commands
            if (message[0] == '/') {
                processCommand(message);
            } else {
                if (conn->connectionState != ConnectionState::OPEN) {
                    std::cerr << "ERR: You must be authenticated to send messages." << std::endl;
                    continue;
                }
                if (isValidContent(message)) sendMessage(message);
            }
        }
    }

    Message UdpClient::getSentMessage(uint16_t messageId){
        for (auto& message : sentMessageVector) {
            if (message.messageId == messageId) {
                return message;
            }
        }
        return Message();
    }

    void UdpClient::sendData(std::vector<uint8_t> data){
        socklen_t server_len = sizeof(server_addr);
        ssize_t sent_bytes = sendto(sock, data.data(), data.size(), 0, 
                            (struct sockaddr *)&server_addr, server_len);
        if (sent_bytes < 0) {
            std::cerr << "ERR: Failed to send CONFIRM message." << std::endl;
            return;
        }
    }
    bool UdpClient::waitForConfirm(uint16_t messageId) {
        auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout);
        
        while (std::chrono::steady_clock::now() < end) {
            
            auto it = std::find_if(sentMessageVector.begin(), sentMessageVector.end(), 
                [&](const Message& msg) { return msg.messageId == messageId; });

            if (it != sentMessageVector.end() && it->confirmed) {
                return true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        
        return false;
    }

    void UdpClient::sendMessage(std::string message){
        uint16_t messageId = messageCounter;
        messageCounter++;

        std::vector<uint8_t> messageData = createMsgMessage(messageId, conn->displayName, message);

        Message msg = Message();
        msg.content = messageData;
        msg.messageId = messageId;
        msg.type = MessageType::MSG;
        msg.sender = Sender::CLIENT;
        msg.confirmed = false;
        msg.sentTime = std::chrono::system_clock::now();

        sentMessageVector.push_back(msg);

        sendData(messageData);
        
        while (msg.retries <= retries) {
            if (waitForConfirm(msg.messageId)) {
                break;
            }
            
            sendData(messageData);
            msg.retries++;
            msg.sentTime = std::chrono::system_clock::now();
        }
    }


    void UdpClient::sendConfirm(uint16_t messageId) {
        std::vector<uint8_t> confirmMessage = createConfirmMessage(messageId);

        socklen_t server_len = sizeof(server_addr);
        ssize_t sent_bytes = sendto(sock, confirmMessage.data(), confirmMessage.size(), 0, 
                            (struct sockaddr *)&server_addr, server_len);
        if (sent_bytes < 0) {
            std::cerr << "ERR: Failed to send CONFIRM message." << std::endl;
            return;
        }
    }

    void UdpClient::processCommand(std::string commandLine){
        std::istringstream cmdStream(commandLine);
        std::string command;
        cmdStream >> command;

        if (command == "/auth") {
            if (conn->connectionState != ConnectionState::AUTH && conn->connectionState != ConnectionState::START) {
                std::cerr << "ERR: Already authenticated." << std::endl;
            }

            conn->connectionState = ConnectionState::AUTH;
            std::string username, secret, displayName, extra;
            cmdStream >> username >> secret >> displayName >> extra;

            if (extra.length() > 0) {
                std::cerr << "ERR: Invalid number of arguments" << std::endl;
                return;
            }
            
            if (!isValidID(username)) {
                std::cerr << "ERR: Invalid username format" << std::endl;
                return;
            }
            if (!isValidSecret(secret)) {
                std::cerr << "ERR: Invalid secret format" << std::endl;
                return;
            }
            if (!isValidDName(displayName)) {
                std::cerr << "ERR: Invalid display name format" << std::endl;
                return;
            }

            processAuth(username, secret, displayName);
            return;
        }
        else if (command == "/join") {
            if (conn->connectionState != ConnectionState::OPEN) {
                std::cerr << "ERR: You must be authenticated to join a channel." << std::endl;
            }

            std::string channelID, extra;
            cmdStream >> channelID >> extra;

            if (extra.length() > 0) {
                std::cerr << "ERR: Invalid number of arguments" << std::endl;
                return;
            }

            if (!isValidID(channelID)) {
                std::cerr << "ERR: Invalid channel ID format" << std::endl;
                return;
            }

            processJoin(channelID);
            return;
        }
        else if (command == "/rename") {
            if (conn->connectionState != ConnectionState::OPEN) {
                std::cerr << "ERR: You must be authenticated to change your display name." << std::endl;
            }
            std::string displayName, extra;
            cmdStream >> displayName >> extra;
            
            if (extra.length() > 0) {
                std::cerr << "ERR: Invalid number of arguments" << std::endl;
                return;
            }

            if (!isValidDName(displayName)) {
                std::cerr << "ERR: Invalid display name format" << std::endl;
                return;
            }

            conn->displayName = displayName;
            return;
        }
        else if (command == "/help") {
            if (command != commandLine){
                std::cerr << "ERR: Invalid number of arguments" << std::endl;
                return;
            }

            std::cout << "Usage:\n"
                    << "{Message} - Send a message to the current chat channel.\n"
                    << "/auth {Username} {Secret} {DisplayName} - Authenticate to the server.\n"
                    << "/join {ChannelID} - Join a specific chat channel.\n"
                    << "/rename {DisplayName} - Change your display name.\n"
                    << "/help - Show this help message.\n";
            return;
        }
        else {
            std::cerr << "ERR: Unknown command." << std::endl;
            return;
        }
    }

    int UdpClient::processAuth(std::string username, std::string secret, std::string displayName){
        uint16_t messageId = messageCounter;
        messageCounter++;

        // Create packet and add data
        std::vector<uint8_t> messageData = createAuthMessage(messageId, username, displayName, secret);
        
        // Set the waiting reply type to AUTH
        {
            std::lock_guard<std::mutex> lock(replyMutex);
            waitingOn.confirmed = false;
            waitingOn.type = MessageType::REPLY;
            waitingOn.messageId = messageId;
        }

        Message msg = Message();
        msg.messageId = 0;
        msg.content = messageData;
        msg.sender = Sender::CLIENT;
        msg.type = MessageType::AUTH;
        msg.confirmed = false;
        msg.sentTime = std::chrono::system_clock::now();
        sentMessageVector.push_back(msg);

        sendData(messageData);
        
        while (msg.retries <= retries) {
            if (waitForConfirm(msg.messageId)) {
                break;
            }
            
            sendData(messageData);
            msg.retries++;
            msg.sentTime = std::chrono::system_clock::now();
        }

        // Wait for the auth response to be processed
        std::unique_lock<std::mutex> ulock(replyMutex);
        authResponseCondition.wait(ulock, [this]{ return waitingOn.type == MessageType::UNKNOWN;});

        // Update the connection state if the auth was successful
        if (conn->connectionState == ConnectionState::OPEN) {
            conn->username = username;
            conn->displayName = displayName;
        } else {
            conn->connectionState = ConnectionState::AUTH;
        }

        return 0;
    }

    int UdpClient::processJoin(std::string channel){
        uint16_t messageId = messageCounter;
        messageCounter++;

        std::vector<uint8_t> messageData = createJoinMessage(messageId, channel, conn->displayName);

        // Set the waiting reply type to JOIN
        {
            std::lock_guard<std::mutex> lock(replyMutex);
            waitingOn.confirmed = false;
            waitingOn.type = MessageType::REPLY;
            waitingOn.messageId = messageId;
        }

        Message msg = Message();
        msg.messageId = messageId;
        msg.content = messageData;
        msg.sender = Sender::CLIENT;
        msg.type = MessageType::JOIN;
        msg.confirmed = false;
        msg.sentTime = std::chrono::system_clock::now();
        sentMessageVector.push_back(msg);

        sendData(messageData);
        
        while (msg.retries <= retries) {
            if (waitForConfirm(msg.messageId)) {
                break;
            }
            
            sendData(messageData);
            msg.retries++;
            msg.sentTime = std::chrono::system_clock::now();
        }

        // Wait for the join response to be processed
        std::unique_lock<std::mutex> ulock(replyMutex);
        authResponseCondition.wait(ulock, [this]{ return waitingOn.type == MessageType::UNKNOWN;});

        return 0;
    }

    void UdpClient::processError(std::string error){
        uint16_t messageId = messageCounter;
        messageCounter++;

        std::vector<uint8_t> messageData = createErrMessage(messageCounter, conn->displayName, error);

        // Send the message over the network
        socklen_t server_len = sizeof(server_addr);
        ssize_t sent_bytes = sendto(sock, messageData.data(), messageData.size(), 0, 
                            (struct sockaddr *)&server_addr, server_len);
        if (sent_bytes < 0) {
            std::cerr << "ERR: Failed to send MSG message." << std::endl;
            return;
        }

        Message msg = Message();
        msg.content = messageData;
        msg.messageId = messageId;
        msg.type = MessageType::MSG;
        msg.sender = Sender::CLIENT;
        msg.confirmed = false;
        msg.sentTime = std::chrono::system_clock::now();
        sentMessageVector.push_back(msg);

        sendData(messageData);
        
        while (msg.retries <= retries) {
            if (waitForConfirm(msg.messageId)) {
                break;
            }
            
            sendData(messageData);
            msg.retries++;
            msg.sentTime = std::chrono::system_clock::now();
        }

    }


}
