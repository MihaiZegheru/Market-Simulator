#include <iostream>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#include <netdb.h> 
#include <netinet/in.h>
#include <sys/types.h>
#include <sys/socket.h>

#include "common.h"
#include "structures.h"

void error(const char *msg) {
    perror(msg);
    exit(0);
}

int main(int argc, char *argv[]) {
    int sockfd, portno, n;
    struct sockaddr_in serv_addr;
    struct hostent *server;

    char buffer[256];
    if (argc < 3) {
       fprintf(stderr,"usage %s hostname port\n", argv[0]);
       exit(0);
    }
    portno = atoi(argv[2]);
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        error("ERROR opening socket");
    }
    server = gethostbyname(argv[1]);
    if (server == NULL) {
        fprintf(stderr,"ERROR, no such host\n");
        exit(0);
    }

    memset((char *) &serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    memcpy((char *)server->h_addr, 
         (char *)&serv_addr.sin_addr.s_addr,
         server->h_length);
    serv_addr.sin_port = htons(portno);
    if (connect(sockfd,(struct sockaddr *) &serv_addr,sizeof(serv_addr)) < 0) {
        error("ERROR connecting");
    }

    int udpfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (udpfd < 0) {
        error("ERROR opening UDP socket");
    }
    if (connect(udpfd,(struct sockaddr *) &serv_addr,sizeof(serv_addr)) < 0) {
        error("ERROR connecting UDP socket");
    }

    Order addOrder = {
        .price = 100.5,
        .id = 1,
        .quantity = 10,
        .side = kSideSell
    };
    int op, msg_len;
    while (true) {
        printf("Please enter the operation: ");
        std::cin >> op;
        memset(buffer, 0, 256);
        if (op == 0) {
            buffer[0] = 0;
            memcpy(buffer + 1, &addOrder, sizeof(addOrder));
            msg_len = sizeof(addOrder) + 1;
        } else {
            std::cout << "Unknown operation" << std::endl;
            continue;
        }

        int len = send_all(sockfd, &buffer, msg_len);
        if (len < 0) {
            error("ERROR writing to socket");
        }

        memset(buffer, 0, 256);
        len = recv_all(sockfd,buffer);
        if (len < 0) error("ERROR reading from socket");
        printf("%s\n",buffer);

        // printf("Please enter the UDP message: ");
        // memset(buffer, 0, 256);
        // fgets(buffer,255,stdin);
        // len = send_all(udpfd, buffer, strlen(buffer));
        // if (len < 0) {
        //     error("ERROR writing to UDP socket");
        // }
    }

    close(sockfd);
    return 0;
}
