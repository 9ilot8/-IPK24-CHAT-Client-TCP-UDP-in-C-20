// Author: Adam Taha
// File: UDP/udp_client_listener.cpp
// description: Receives UDP packets, validates message flow, and processes protocol-specific server events.

#include "udp_client.h"

namespace udpclient {

    // Listening loop for server messages
    void UdpClient::listenServerMessages(int sock) {
        char buffer[1024] = {0};

        while (true) {
            if (conn->connectionState == ConnectionState::END) {
                break;
            }

            int valread;
            if (conn->connectionState == ConnectionState::AUTH) {
                socklen_t server_len = sizeof(auth_addr);
                valread = recvfrom(sock, buffer, 1024, 0, (struct sockaddr*)&auth_addr, &server_len);
            } else {
                socklen_t server_len = sizeof(server_addr);
                valread = recvfrom(sock, buffer, 1024, 0, (struct sockaddr*)&server_addr, &server_len);
            }
             

            if (valread < 0) {
                if (conn->connectionState == ConnectionState::END) {
                    break;
                } else {
                    std::cerr << "ERR: Failed to read from socket" << std::endl;
                    shutdownGracefully();
                    exit(EXIT_FAILURE);
                }
            } else if (valread == 0) {
                std::cout << "Server disconnected" << std::endl;
                shutdownGracefully();
                exit(EXIT_SUCCESS);
            } else {
                std::vector<uint8_t> message(buffer, buffer + valread / sizeof(uint8_t)); // Construct vector from buffer
                processServerMessage(message);
            }
        }
    }

    bool UdpClient::wasMessageAlreadyReceived(uint16_t messageId) {
        for (auto& message : receivedMessageVector) {
            if (message.messageId == messageId) {
                return true;
            }
        }
        return false;
    }


    void UdpClient::processServerMessage(std::vector<uint8_t> raw_message) {
        if (raw_message.size() < 3) {
            std::cerr << "ERR: Invalid message size." << std::endl;
            return;
        }

        // Extract message type and check if it's valid
        uint8_t messageTypeValue = raw_message[0];
        MessageType messageType = static_cast<MessageType>(messageTypeValue);
        

        // Extract messageId
        uint16_t messageIdNetworkOrder;
        memcpy(&messageIdNetworkOrder, raw_message.data() + 1, sizeof(uint16_t));
        uint16_t messageId = ntohs(messageIdNetworkOrder);

        if (wasMessageAlreadyReceived(messageId) && messageType != MessageType::CONFIRM) {
            sendConfirm(messageId);
            return;
        }

        size_t offset = 3;

        switch (messageType) {
            case MessageType::CONFIRM:
                onConfirmReceived(messageId);
                break;
            case MessageType::REPLY:
                {
                    if (conn->connectionState == ConnectionState::START) {
                        std::string err = "Received unexpected REPLY message.";
                        processError(err);
                        return;
                    }
                    uint8_t result = raw_message[offset++];
                    memcpy(&messageIdNetworkOrder, raw_message.data() + offset, sizeof(uint16_t));
                    uint16_t refMessageId = ntohs(messageIdNetworkOrder);
                    offset += 2;
                    std::vector<uint8_t> content(raw_message.begin() + offset, raw_message.end() - 1);
                    onReplyReceived(messageId, result, refMessageId, content);
                }
                break;
            case MessageType::MSG:
                {
                    if (conn->connectionState != ConnectionState::OPEN) {
                        std::string err = "Received MSG message while not authenticated.";
                        processError(err);
                        return;
                    }
                    std::string displayName(raw_message.begin() + offset, std::find(raw_message.begin() + offset, raw_message.end(), 0));
                    offset += displayName.size() + 1;
                    std::vector<uint8_t> content(raw_message.begin() + offset, raw_message.end() - 1);
                    onMsgReceived(messageId, displayName, content);
                }
                break;
            case MessageType::ERROR:
                {
                    std::string displayName(raw_message.begin() + offset, std::find(raw_message.begin() + offset, raw_message.end(), 0));
                    offset += displayName.size() + 1;
                    std::vector<uint8_t> content(raw_message.begin() + offset, raw_message.end() - 1);
                    onErrorReceived(messageId, displayName, content);
                }
                break;
            case MessageType::BYE:
                std::cout << "Server closed the connection" << std::endl;
                sendConfirm(messageId);
                shutdownGracefully(false);
                break;
            default:
                std::cerr << "ERR: Invalid message type." << std::endl;
                sendConfirm(messageId);
                processError("Invalid message type.");
                break;
        }
    }

    void UdpClient::onConfirmReceived(uint16_t messageId){
        for (auto& message : sentMessageVector) {
            if (message.messageId == messageId) {
                message.confirmed = true;
                break;
            }
        }
    }
    void UdpClient::onReplyReceived(uint16_t messageId, uint8_t result, uint16_t refMessageId, std::vector<uint8_t> content){

        Message msg = Message();
        msg.messageId = messageId;
        msg.content = content;
        msg.type = MessageType::REPLY;
        msg.sender = Sender::SERVER;
        msg.confirmed = true;
        receivedMessageVector.push_back(msg);


        if (messageId == waitingOn.messageId) {
            if (result == 1) {
                if (getSentMessage(waitingOn.messageId).type == MessageType::AUTH) {
                    if (conn->connectionState == ConnectionState::AUTH) {
                        std::cout << "Successfully authenticated as " << conn->displayName << std::endl;
                        server_addr = auth_addr;
                        conn->connectionState = ConnectionState::OPEN;
                    } else {
                        std::cerr << "ERR: Received unexpected REPLY message." << std::endl;
                        processError("Received unexpected REPLY message.");
                    }
                }
                std::cerr << "Success: " + std::string(content.begin(), content.end()) << std::endl;
            } else {
                std::cerr << "Failure: " + std::string(content.begin(), content.end()) << std::endl;
            }
            waitingOn.type = MessageType::UNKNOWN;
            authResponseCondition.notify_one();
        } else {
            std::cerr << "ERR: Received unexpected REPLY message." << std::endl;
            processError("Received unexpected REPLY message.");
        }
        sendConfirm(messageId);

    }

    void UdpClient::onMsgReceived(uint16_t messageId, std::string displayName, std::vector<uint8_t> content){
        // Print the received message to stdout in the required format
        Message msg = Message();
        msg.messageId = messageId;
        msg.content = content;
        msg.type = MessageType::MSG;
        msg.sender = Sender::SERVER;
        msg.confirmed = true;
        receivedMessageVector.push_back(msg);

        std::cout << displayName << ": " << std::string(content.begin(), content.end()) << std::endl;
        sendConfirm(messageId);
        
    }

    void UdpClient::onErrorReceived(uint16_t messageId, std::string displayName, std::vector<uint8_t> content){
        Message msg = Message();
        msg.messageId = messageId;
        msg.content = content;
        msg.type = MessageType::ERROR;
        msg.sender = Sender::SERVER;
        msg.confirmed = true;
        receivedMessageVector.push_back(msg);

        // Print the error message to stderr in the required format  
        std::cerr << "ERR FROM " << displayName << ": " << std::string(content.begin(), content.end()) << std::endl;

        sendConfirm(messageId);
        shutdownGracefully();
    }
};
