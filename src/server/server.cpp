#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <netinet/in.h>
#include <sys/epoll.h>
#include <sys/types.h> 
#include <sys/socket.h>

#include "common.h"

#define MAX_EVENTS 10

struct epoll_event ev, events[MAX_EVENTS];
char buffer[256];

void error(const char *msg) {
    perror(msg);
    exit(1);
}

int main(int argc, char *argv[]) {
    int listenfd, newsockfd, portno;
    socklen_t clilen;
    struct sockaddr_in serv_addr, cli_addr;
    int n;
    if (argc < 2) {
        fprintf(stderr,"ERROR, no port provided\n");
        exit(1);
    }

    listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd < 0) {
    error("ERROR opening socket");
    }
    memset((char *) &serv_addr, 0, sizeof(serv_addr));

    portno = atoi(argv[1]);
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(portno);

    if (bind(listenfd, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) < 0) {
        error("ERROR on binding");
    } 

    listen(listenfd, 5);

    int epollfd = epoll_create1(0);
    if (epollfd == -1) {
        error("epoll_create1");
    }

    ev.events = EPOLLIN;
    ev.data.fd = listenfd;
    if (epoll_ctl(epollfd, EPOLL_CTL_ADD, listenfd, &ev) == -1) {
        perror("epoll_ctl: listen_sock");
        exit(EXIT_FAILURE);
    }

    while (true) {
        int nfds = epoll_wait(epollfd, events, MAX_EVENTS, -1);
        if (nfds == -1) {
            error("epoll_wait");
        }

        for (int i = 0; i < nfds; ++i) {
            if (events[i].data.fd == listenfd) {
                clilen = sizeof(cli_addr);
                newsockfd = accept(listenfd, (struct sockaddr *) &cli_addr, &clilen);
                if (newsockfd == -1) {
                    perror("accept");
                    continue;
                }
                printf("New connection accepted, fd: %d\n", newsockfd);
                ev.events = EPOLLIN | EPOLLET;
                ev.data.fd = newsockfd;
                if (epoll_ctl(epollfd, EPOLL_CTL_ADD, newsockfd, &ev) == -1) {
                    error("epoll_ctl: conn_sock");
                }
            } else {
                memset(buffer, 0, 256);
                int len = recv_all(events[i].data.fd, buffer);
                if (len <= 0) {
                    if (len == 0) {
                        close(events[i].data.fd);
                    } else {
                        perror("read");
                    }
                    if (epoll_ctl(epollfd, EPOLL_CTL_DEL, events[i].data.fd, NULL) == -1) {
                        error("epoll_ctl: conn_sock");
                    }
                } else {
                    printf("Here is the message: %s\n",buffer);
                    len = send_all(events[i].data.fd,"I got your message",18);
                    if (len < 0) error("ERROR writing to socket");
                }
            }
        }
    }

    close(newsockfd);
    close(listenfd);
    return 0; 
}
