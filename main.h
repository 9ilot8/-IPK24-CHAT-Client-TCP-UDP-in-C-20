// Author: Adam Taha
// File: main.h
// description: Declares the main entry function and signal handler used to terminate the client cleanly.

#ifndef MAIN_H
#define MAIN_H

#include "UDP/udp_client.h"
#include "TCP/tcp_client.h"



int main(int argc, char* argv[]);
void signalHandler(int signal);



#endif // MAIN_H
