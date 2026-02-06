// Author: Adam Taha
// File: TCP/tcp_client_core.cpp
// description: Implements TCP client initialization, connection setup, lifecycle control, and graceful shutdown.

#include "tcp_client.h"

namespace tcpclient {
    TcpClient::TcpClient(const std::string& server_hostname, uint16_t server_port) {
        conn = std::make_unique<Connection>();

        // Create a socket
        sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) {
            std::cerr << "ERR: Failed to create socket." << std::endl;
            exit(EXIT_FAILURE);
        }

        // Initialize server details
        sockaddr_in server_addr;
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(server_port);
        if (inet_pton(AF_INET, server_hostname.c_str(), &(server_addr.sin_addr)) <= 0) {
            std::cerr << "ERR: Failed to setup server address" << std::endl;
            exit(EXIT_FAILURE);
        }
        // Connect to the server
        if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
            std::cerr << "ERR: Failed to connect to the server" << std::endl;
            exit(EXIT_FAILURE);
        }
    }

    void TcpClient::run(){
        conn->connectionState = ConnectionState::START;

        // Server messages loop
        // incomming traffic is running on its own thread
        std::thread incomingTraffic(&TcpClient::listenServerMessages, this, sock);
        inputLoop();
    }
        
    TcpClient::~TcpClient() {
        shutdownGracefully();
    }

    // Peacefully shutdown the connection
    void TcpClient::shutdownGracefully(bool sendBye) {
        if (conn->connectionState != ConnectionState::END) {
            // Send BYE message
            if (sendBye){
                std::string message = "BYE\r\n";
                if (send(sock, message.c_str(), message.length(), 0) < 0) {
                    std::cerr << "ERR: Failed to send BYE message to server" << std::endl;
                }
            }
            
            // Set connection state to END
            conn->connectionState = ConnectionState::END;
            
            // Join the incoming traffic thread if it's still running
            if (incomingTraffic.joinable()) {
                incomingTraffic.join();
            }

            // Close the socket
            close(sock);

            exit(EXIT_SUCCESS);
        }
    }
}
