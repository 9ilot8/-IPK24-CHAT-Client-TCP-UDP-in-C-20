// Author: Adam Taha
// File: main.cpp
// description: Program entry point that parses CLI arguments, resolves the server address, and starts the TCP or UDP client.

#include "main.h"
#include "UDP/udp_client.h"
#include "TCP/tcp_client.h"

using namespace tcpclient;
using namespace udpclient;

TcpClient *TcpClientInstance = nullptr;
UdpClient *UdpClientInstance = nullptr;

void signalHandler(int signal);


int main(int argc, char *argv[]) {
    std::string protocol;
    std::string server = "";
    uint16_t port = 4567;
    uint16_t timeout = 250;
    uint8_t retries = 3;
    
    int opt;
    while ((opt = getopt(argc, argv, "t:s:p:d:r:h")) != -1) {
        switch (opt) {
            case 't':
                protocol = optarg;
                break;
            case 's':
                server = optarg;
                break;
            case 'p':
                port = std::stoi(optarg);
                break;
            case 'd':
                timeout = std::stoi(optarg);
                break;
            case 'r':
                retries = std::stoi(optarg);
                break;
            case 'h':
                std::cout << "Usage: " << argv[0] << " [-t tcp|udp] [-s server] [-p port] [-d timeout (UDP only)] [-r retries (UDP only)]" << std::endl;
                return 0;
            default:
                std::cerr << "Invalid argument" << std::endl;
                return 1;
        }
    }

    if (server.empty()) {
        std::cerr << "Server address must be specified with -s" << std::endl;
        return 1;
    }

    if (protocol.empty()) {
        std::cerr << "Protocol must be specified with -t" << std::endl;
        return 1;
    }

    // Convert server hostname to IP address
    struct hostent *he = gethostbyname(server.c_str());
    if (he == nullptr) {
        std::cerr << "Unable to resolve server hostname" << std::endl;
        return 1;
    }

    struct in_addr **addr_list = (struct in_addr **)he->h_addr_list;
    char ip[INET_ADDRSTRLEN];
    if (addr_list[0] != nullptr) {
        // Convert the binary IP address to a readable string
        inet_ntop(AF_INET, addr_list[0], ip, sizeof(ip));
        server = ip;
    } else {
        std::cerr << "No IP addresses found for server" << std::endl;
        return 1;
    }

    std::signal(SIGINT, signalHandler);

    if (protocol == "udp") {
        UdpClient udpClient(server, port, timeout, retries);
        UdpClientInstance = &udpClient;
        udpClient.run();
    } else if (protocol == "tcp") {
        TcpClient tcpClient(server, port);
        TcpClientInstance = &tcpClient;
        tcpClient.run();
    } else {
        std::cerr << "Invalid protocol. Must be 'udp' or 'tcp'." << std::endl;
        return 1;
    }

    return 0;
}

void signalHandler(int signal) {
    if (signal == SIGINT) {
        if (TcpClientInstance != nullptr) {
            TcpClientInstance->shutdownGracefully();
        }
        if (UdpClientInstance != nullptr) {
            UdpClientInstance->shutdownGracefully();
            return;
        }
        exit(EXIT_SUCCESS);
    }
}
