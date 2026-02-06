// Author: Adam Taha
// File: TCP/tcp_client_listener.cpp
// description: Receives TCP server messages, dispatches handlers, and updates client state from incoming events.

#include "tcp_client.h"

namespace tcpclient {

    // Listening loop for server messages
    void TcpClient::listenServerMessages(int sock){
        char buffer[1024] = {0};

        while (true) {
            if (conn->connectionState == ConnectionState::END) {
                break;
            }

            int valread = read(sock, buffer, 1024);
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
                std::string message(buffer, valread);
                processServerMessage(message);
            }
        }
    }

    void TcpClient::processServerMessage(std::string message) {
        
        // Split the message into words
        std::istringstream iss(message);
        std::string messageType;
        iss >> messageType;
        

        // Check the message type and process it accordingly
        if (messageType == "ERR") {
            onErrorReceived(message);
        } 
        else if (messageType == "REPLY") {
            if (conn->connectionState == ConnectionState::START) {
                std::string err = "Received unexcepted REPLY message.";
                processError(err);
            }
            onReplyReceived(message);
        }
        else if (messageType == "MSG") {
            if (conn->connectionState != ConnectionState::OPEN) {
                std::string err = "Received MSG message while not authenticated.";
                processError(err);
            }
            onMsgReceived(message);
        } 
        else if (messageType == "BYE") {
            shutdownGracefully(false);
            exit(EXIT_SUCCESS);    
        } 
        else {
            std::string err = "Invalid message type..";
            processError(err);
        }
    }

    void TcpClient::onReplyReceived(const std::string& response) { 
        std::lock_guard<std::mutex> lock(replyMutex);
        std::istringstream iss(response);
        std::string messageType, status, keyword, message;

        iss >> messageType >> status >> keyword;
        std::getline(iss >> std::ws, message);

        if (status == "OK") {
            if (waitingOnReplyType == MessageType::AUTH) {
                conn->connectionState = ConnectionState::OPEN;
            }
            std::cerr << "Success: " + message << std::endl;
        } else {
            if (waitingOnReplyType == MessageType::AUTH){
                conn->connectionState = ConnectionState::AUTH;
            }
            std::cerr << "Failure: " + message << std::endl;
        }
        waitingOnReplyType = MessageType::UNKNOWN;
        authResponseCondition.notify_one(); // Signal the condition variable
    }

    void TcpClient::onMsgReceived(const std::string& response) {
        std::istringstream iss(response);
        std::string messageType, keywordFROM, displayName, keywordIS, message;

        iss >> messageType >> keywordFROM >> displayName >> keywordIS;
        std::getline(iss >> std::ws, message);

        if (keywordFROM != "FROM" && keywordIS != "IS") {
            return;
        }

        std::cout << displayName << ": " << message << std::endl;    
    }

    void TcpClient::onErrorReceived(const std::string& response) {
        std::istringstream iss(response);
        std::string messageType, keywordFROM, displayName , keywordIS , message;

        iss >> messageType >> keywordFROM >> displayName >> keywordIS;
        std::getline(iss >> std::ws, message);

        std::cerr << "ERR FROM "+ displayName + ": " + message << std::endl;
        shutdownGracefully();
    }
}
