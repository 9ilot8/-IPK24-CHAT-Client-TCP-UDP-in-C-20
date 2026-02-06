// Author: Adam Taha
// File: TCP/tcp_client_sender.cpp
// description: Handles user input, client commands, and outgoing TCP protocol messages.

#include "tcp_client.h"

namespace tcpclient {

    // Client input loop for sending messages
    void TcpClient::inputLoop() {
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
                sendMessage(message);
            }
        }
    }

    void TcpClient::sendMessage(std::string message) {
        if (!isValidContent(message) && message.length() > 0) {
            std::cerr << "ERR: Invalid message content. Message: '" + message + "'" << std::endl;
            return;
        }
        message = "MSG FROM " + conn->displayName + " IS " + message + "\r\n";
        // Send message to server
        if (send(sock, message.c_str(), message.length(), 0) < 0) {
            std::cerr << "ERR: Failed to send message to server" << std::endl;
            return;
        }
        return;
    }

    void TcpClient::processCommand(std::string commandLine) {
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

    int TcpClient::processAuth(std::string username, std::string secret, std::string displayName) {
        std::string message = "AUTH " + username + " AS " + displayName + " USING " + secret + "\r\n";
        
        // Set the waiting reply type to AUTH
        {
            std::lock_guard<std::mutex> lock(replyMutex);
            waitingOnReplyType = MessageType::AUTH;
        }

        // Send AUTH message to server
        if (send(sock, message.c_str(), message.length(), 0) < 0) {
            std::cerr << "ERR: Failed to send AUTH message to server." << std::endl;
            return -1;
        }

        // Wait for the auth response to be processed
        std::unique_lock<std::mutex> ulock(replyMutex);
        authResponseCondition.wait(ulock, [this]{ return waitingOnReplyType == MessageType::UNKNOWN;});

        // Update the connection state if the auth was successful
        if (conn->connectionState == ConnectionState::OPEN) {
            conn->username = username;
            conn->displayName = displayName;
        } else {
            conn->connectionState = ConnectionState::AUTH;
        }

        return 0;
    }

    int TcpClient::processJoin(std::string channel) {
        std::string message = "JOIN " + channel + " AS " + conn->displayName + "\r\n";
        
        {
            std::lock_guard<std::mutex> lock(replyMutex);
            waitingOnReplyType = MessageType::JOIN;
        }

        // Send JOIN message to server
        if (send(sock, message.c_str(), message.length(), 0) < 0) {
            std::cerr << "ERR: Failed to send JOIN message to server." << std::endl;
            return -1;
        }

        // Wait for the join response to be processed by the message handler
        std::unique_lock<std::mutex> ulock(replyMutex);
        authResponseCondition.wait(ulock, [this]{ return waitingOnReplyType == MessageType::UNKNOWN;});

        return 0;
    }

    void TcpClient::processError(std::string error) {
        std::cerr << "ERR: " + error << std::endl;
        std::string message = "ERR FROM " + conn->displayName + " IS " + error + "\r\n";
        conn->connectionState = ConnectionState::ERROR;

        // Send JOIN message to server
        if (send(sock, message.c_str(), message.length(), 0) < 0) {
            std::cerr << "ERR: Failed to send ERR message to the server." << std::endl;
        }
    }
}
