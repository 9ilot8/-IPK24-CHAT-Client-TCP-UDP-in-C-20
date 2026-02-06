// Author: Adam Taha
// File: UDP/udp_client_core.cpp
// description: Implements UDP client setup, runtime loop, and graceful shutdown behavior.

#include "udp_client.h"

namespace udpclient {
    UdpClient::UdpClient(
            const std::string& server_hostname, 
            uint16_t server_port,
            uint16_t timeout,
            uint8_t retries
            ) {
        conn = std::make_unique<Connection>();
        conn->serverHostname = server_hostname;

        this->timeout = timeout;
        this->retries = retries;
        
        // Create a socket
        sock = socket(AF_INET, SOCK_DGRAM, 0);
        if (sock < 0) {
            std::cerr << "ERR: Failed to create socket." << std::endl;
            exit(EXIT_FAILURE);
        }

        // Initialize server details
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(server_port);
        if (inet_pton(AF_INET, conn->serverHostname.c_str(), &(server_addr.sin_addr)) <= 0) {
            std::cerr << "ERR: Failed to setup server address" << std::endl;
            exit(EXIT_FAILURE);
        }
    }

    void UdpClient::run(){
        conn->connectionState = ConnectionState::START;

        // Server messages loop
        std::thread incomingTraffic(&UdpClient::listenServerMessages, this, sock);
        inputLoop();
    }

    UdpClient::~UdpClient() {
        shutdownGracefully();
    }

    void UdpClient::shutdownGracefully(bool sendBye) {
        if (conn->connectionState != ConnectionState::END) {
            // Send BYE message
            if (sendBye) {
                std::vector<uint8_t> messageData = createByeMessage(messageCounter);
                messageCounter++;


                ssize_t sent_bytes = sendto(sock, messageData.data(), messageData.size(), 0, 
                                    (struct sockaddr *)&server_addr, sizeof(server_addr));
                if (sent_bytes < 0) {
                    std::cerr << "ERR: Failed to send BYE message." << std::endl;
                    return;
                }
            }

            // Set connection state to END
            conn->connectionState = ConnectionState::END;

            // Close the socket
            close(sock);

            // Join the incoming traffic thread if it's still running
            if (incomingTraffic.joinable()) {
                incomingTraffic.join();
            }

            std::cout << "Connection closed." << std::endl;
            exit(EXIT_SUCCESS);
        }
    }
}
