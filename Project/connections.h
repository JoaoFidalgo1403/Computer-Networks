// connections.h

#ifndef CONNECTIONS_H  // Include guards to prevent multiple inclusion
#define CONNECTIONS_H 1

// Function declaration
extern char buffer[128];
int UDPclient(char* message, char* port, char* server_ip);
int TCPclient(char* message,long size, char* port, char* server_ip);

#endif