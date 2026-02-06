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
    int fd, newfd, errcode;
    ssize_t n;
    socklen_t addrlen;
    struct addrinfo hints, *res;
    struct sockaddr_in addr;

    char buffer[128];


    fd = socket(AF_INET, SOCK_STREAM, 0);     // TCP Socket
    if(fd== -1) /*error*/ exit(1);

    memset(&hints, 0, sizeof hints);
    hints.ai_family=AF_INET;                // IPv4
    hints.ai_socktype=SOCK_STREAM;          // TCP socket
    hints.ai_flags=AI_PASSIVE;

    errcode=getaddrinfo(NULL, PORT, &hints, &res);
    if(errcode!=0)
    {
        perror("failed to find address");
        exit(1);
    }

    n=bind(fd, res->ai_addr, res->ai_addrlen);
    if(n==-1) /*error*/ exit(1);

    printf("[+] Bind to address: %d:%s, %d\n", AF_INET, PORT, SOCK_STREAM);

    if(listen(fd, 5)==-1)
    {
        perror("[-] Failed to Listen");
        exit(1);
    }
    printf("[+] Listening...\n");

    while(1)
    {
        addrlen=sizeof(addr);
        newfd = accept(fd, (struct sockaddr*)&addr, &addrlen);
        if(newfd == -1) 
        {
            fprintf(stderr, "[-] Failed to accept connection.\n");
            exit(1);
        }

        n=read(newfd, buffer, 128);
        if(n==-1) exit(1);
        write(1, "received: ", 10); write(1, buffer, n); write(1, "\n", 1);

        n=write(newfd, buffer, n);
        if(newfd == -1) 
        {
            fprintf(stderr, "[-] Failed to write");
            exit(1);
        }

        close(newfd);
    }
    
    freeaddrinfo(res);
    close(fd);
}