/*
 * server_UDP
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

#define PORT "58011"

int main(void)
{
    int fd, errcode;
    ssize_t n;
    socklen_t addrlen;
    struct addrinfo hints, *res;
    struct sockaddr_in addr;

    char buffer[128];

    printf("[+] Initializing...\n");

    fd = socket(AF_INET, SOCK_DGRAM, 0);     // UDP Socket
    if(fd== -1)
    {
        fprintf(stderr,"[-] Failed to create Socket.");
        exit(1);
    }
    memset(&hints, 0, sizeof hints);
    hints.ai_family=AF_INET;
    hints.ai_socktype=SOCK_DGRAM;

    errcode=getaddrinfo(NULL, PORT, &hints, &res);
    if(errcode!=0)
    {
        fprintf(stderr,"[-] Failed to get Address info.");
        exit(1);
    }
    n=bind(fd, res->ai_addr, res->ai_addrlen);
    if(n==-1)
    {
        fprintf(stderr,"[-] Failed to Bind.");
        exit(1);
    }

    printf("[+] Bind to port %s\n", PORT);
    printf("[+] Waiting for communication...\n");

    while(1)
    {
        addrlen=sizeof(addr);
        n=recvfrom(fd, buffer, 128, 0, (struct sockaddr*) &addr, &addrlen);
        if(n==-1)
        {
            fprintf(stderr,"[-] Failed to receive.");    
            exit(1);
        }
        write(1, "received: ", 10); write(1, buffer, n); write(1, "\n", 1);

        n=sendto(fd, buffer, n, 0, (struct sockaddr*) &addr, addrlen);
        if(n==-1)
        {
            fprintf(stderr,"Failed to send to.\n");
            exit(1);
        }
    }

    freeaddrinfo(res);
    close(fd);
}