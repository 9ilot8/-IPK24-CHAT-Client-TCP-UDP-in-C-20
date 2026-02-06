
# IPK24 - CHAT Client (Project 1)

## Contents
1. [Introduction](#introduction)
2. [Structure](#structure)
3. [Theory](#theory)
4. [Implementation](#implementation)
5. [Testing](#testing)
6. [Bibliography](#bibliography)

## Introduction
This project implements a chat client that uses the `IPK24-CHAT` protocol.  
The client is written in C++20 and uses only standard libraries.

The client supports both TCP and UDP communication.  
The project structure is simple, effective, and sufficient for the project scope.

The project is built using a `Makefile`.

## Structure
`main.cpp` - Validates input arguments and controls the whole program.  
`client.h` - Parent class for TCP and UDP client classes.

- TCP: All TCP-related files are in the `/TCP` directory.
  `tcp_client_core.cpp` - Initializes the TCP client.  
  `tcp_client_sender.cpp` - Handles correct sending of messages to the server.  
  `tcp_client_listener.cpp` - Handles correct receiving of messages from the server.

- UDP: All UDP-related files are in the `/UDP` directory.
  `udp_client_core.cpp` - Initializes the UDP client.  
  `udp_client_sender.cpp` - Handles correct sending of messages to the server.  
  `udp_client_listener.cpp` - Handles correct receiving of messages from the server.  
  `udp_client_message_constructor.cpp` - Constructs messages for UDP transport.

- Validators:
  `validators.cpp` - Validates sent and received data according to the `IPK24-CHAT` protocol.

## Theory
- TCP: TCP is connection-oriented, so implementation is easier because no extra transport-level checks are needed in the application logic. TCP provides reliable delivery, preserving message order and preventing loss or duplication.

- UDP: UDP is connectionless, so no persistent connection is established or maintained between client and server. UDP implementation is more complex because the application must handle possible message loss, duplication, and ordering.

## Implementation
Each protocol has its own main class. Because many behaviors are shared, both classes inherit from a common parent class.

### Sending and Receiving Data
- For incoming data, both protocols use a dedicated `thread` that actively listens to the server.
- Outgoing data is sent from the main thread.
- Communication between receive and send logic uses class variables and semaphores.

### Processing Incoming Messages
- After a message is received, its validity is checked first using `validateMessage()`.
- If the message is valid, it is processed and the corresponding action is executed based on its content.
- Individual actions are split into separate functions for clarity and easier maintenance.

### User Interface
- The client uses a simple interface that allows entering commands and sending messages.

### Error Handling
- When an error occurs, a corresponding error message is printed and the program exits.

### Future Improvements
- Additional features can be added in the future, such as encrypted communication or a graphical user interface.

## Testing
The following tools were used for testing:
- Wireshark: for monitoring communication and debugging individual messages.
- NetCat: for simulating a local server.
- Test repository: `https://git.fit.vutbr.cz/xvarec06/ipk-client-test-server`

UDP testing was significantly more difficult because individual packets are not easily human-readable.

## Bibliography
Socket Programming in C. GeeksforGeeks [online]. Akshat Sinha: GeeksforGeeks, 09 Jan 2009. Available at: https://www.geeksforgeeks.org/socket-programming-cc/
