#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <string.h>
#include "connections.h"

#define BUFFER_INCREMENT 1024

#define PORT "58011"
#define SERVER_IP "tejo.tecnico.ulisboa.pt"

char buffer[128];

long TCP_write(int fd, char* message, long size){
    long bytesWritten = 0;
    int n;
    long sizeWrite;   
    do{ 
        if(bytesWritten+1024 > size){
            sizeWrite = size-bytesWritten;
        } else{
            sizeWrite = 1024;
        }
        n = write(fd, message + bytesWritten, sizeWrite);
        if (n==-1) {perror("Error"); return -1;}
        bytesWritten += n;
    } while(bytesWritten < size);
    return bytesWritten;
}

long TCP_read(int fd, char* buffer) {
    int n;
    long bytesRead = 0;
    char *message = (char *)malloc(BUFFER_INCREMENT);

    if (message == NULL) {
        perror("Failed to allocate memory for buffer");
        return -1;
    }

    do {
        n = read(fd, message + bytesRead, BUFFER_INCREMENT);
        bytesRead += n;

        if (n == -1) {
            perror("Error reading from socket");
            free(message);
            return -1;
        } else if (n == 0) {
            break;
        }
        char *temp = realloc(message, bytesRead + BUFFER_INCREMENT);
        if (temp == NULL) {
            perror("Error reallocating memory");
            free(message);
            return -1;
        }
        message = temp;
    } while (1);
    buffer = message;  // Assign the final result to the pointer passed as an argument
    printf("bytesRead: %ld\n", bytesRead);
    return bytesRead;
}

int UDPclient(char* message, char* port, char* server_ip)
{

    int fd, errcode;
    ssize_t n;
    socklen_t addrlen;
    struct addrinfo hints, *res;
    struct sockaddr_in addr;

    if (port==NULL) port = PORT;
    if (server_ip==NULL) server_ip = SERVER_IP;

    fd = socket(AF_INET, SOCK_DGRAM, 0);     // UDP Socket
    if(fd== -1)
    {
        fprintf(stderr,"[-] Failed to create Socket.");
        exit(1);
    }

    memset(&hints, 0, sizeof hints);
    hints.ai_family=AF_INET;                // IPv4
    hints.ai_socktype=SOCK_DGRAM;           // UDP socket

    errcode=getaddrinfo(SERVER_IP, PORT, &hints, &res);
    if(errcode!=0)
    {
        fprintf(stderr,"[-] Failed to get Address info.");
        exit(1);
    }

    n=sendto(fd, message, strlen(message), 0, res->ai_addr, res->ai_addrlen);
    if(n==-1){
        fprintf(stderr,"[-] Failed to send to.");
        exit(1);
    }
    
    //FAZER WHILE AQUI
    n=recvfrom(fd, buffer, 128, 0, (struct sockaddr*) &addr, &addrlen);
    if(n==-1){fprintf(stderr, "[-] Failed to read."); exit(1);}

    freeaddrinfo(res);
    close(fd);
}


int TCPclient(char* message, long size, char* port, char* server_ip)
{
    int fd, errcode;
    ssize_t n;
    socklen_t addrlen;
    struct addrinfo hints, *res;
    struct sockaddr_in addr;

    char input[128];

    if (port==NULL) port = PORT;
    if (server_ip==NULL) server_ip = SERVER_IP;

    fd = socket(AF_INET, SOCK_STREAM, 0);     // TCP Socket
    if(fd== -1) {fprintf(stderr, "[-] Socket error."); exit(1);}

    memset(&hints, 0, sizeof hints);
    hints.ai_family=AF_INET;                // IPv4
    hints.ai_socktype=SOCK_STREAM;           // TCP socket

    errcode=getaddrinfo(SERVER_IP, PORT, &hints, &res);
    if(errcode!=0) {perror("[-] Getaddrinfo error.");
    freeaddrinfo(res);
    exit(1);}

    n=connect(fd, res->ai_addr, res->ai_addrlen);
    if(n==-1) {fprintf(stderr, "[-] Connect error.");
    freeaddrinfo(res);
    exit(1);}

    n=TCP_write(fd, message, size);
    if(n==-1){fprintf(stderr, "[-] Error while writing.");
    freeaddrinfo(res);
    exit(1);}

    n=TCP_read(fd, buffer);
    if(n==-1){fprintf(stderr, "[-] Failed to read."); 
    freeaddrinfo(res);
    exit(1);}

    freeaddrinfo(res);
    close(fd);
}
