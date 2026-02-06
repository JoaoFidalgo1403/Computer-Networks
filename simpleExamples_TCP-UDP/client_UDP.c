/*
 * client_UDP
 */

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <string.h>

#define PORT "58001"
#define SERVER_IP NULL //"192.168.1.24"

int main(void)
{
    printf("[+] Initializing...\n");

    int fd, errcode;
    ssize_t n;
    socklen_t addrlen;
    struct addrinfo hints, *res;
    struct sockaddr_in addr;

    char buffer[128];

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

    printf("[+] Sending message...\n");

    n=sendto(fd, "Hello!\n", 7, 0, res->ai_addr, res->ai_addrlen);
    if(n==-1) /*error*/ exit(1);

    n=sendto(fd, "Hello!\n", 7, 0, res->ai_addr, res->ai_addrlen);
    if(n==-1)
    {
        fprintf(stderr,"[-] Failed to send to.");
        exit(1);
    }
    addrlen=sizeof(addr);
    n=recvfrom(fd, buffer, 128, 0, (struct sockaddr*) &addr, &addrlen);
    if(n==-1) exit(1);

    write(1, "echo: ", 6); write(1, buffer, n);
    
    freeaddrinfo(res);
    close(fd);
}