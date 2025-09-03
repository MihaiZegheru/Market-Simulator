#include "market_server.h"

#include <iostream>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/epoll.h>
#include <sys/types.h> 
#include <sys/socket.h>

#include "market/common/common.h"
#include "market/common/structures.h"

#define MAX_EVENTS 10

struct epoll_event ev, events[MAX_EVENTS];
char buffer[256];

MarketServer::~MarketServer() {
    Stop();
}

void MarketServer::Start(int port) {
    InitializeSockets(port);
    std::cout << "Server started on port " << port << std::endl;
    running_ = true;

    listen(listenfd_, 5);

    while(running_) {
        int nfds = epoll_wait(epollfd_, events, MAX_EVENTS, -1);
        if (nfds == -1) {
            error("epoll_wait");
        }

        for (int i = 0; i < nfds; ++i) {
            if (events[i].data.fd == listenfd_) {
                HandleNewConnection();
            } else {
                HandleTCPMessage(events[i].data.fd);
            }
        }
    }
}

void MarketServer::Stop() {
    running_ = false;
    close(listenfd_);
    close(epollfd_);
}

void MarketServer::InitializeSockets(int port) {
    struct sockaddr_in serv_addr;

    listenfd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd_ < 0) {
        error("ERROR opening socket");
    }
    memset((char *) &serv_addr, 0, sizeof(serv_addr));

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(port);
    if (bind(listenfd_, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) < 0) {
        error("ERROR on binding");
    }

    epollfd_ = epoll_create1(0);
    if (epollfd_ == -1) {
        error("epoll_create1");
    }
    ev.events = EPOLLIN;
    ev.data.fd = listenfd_;
    if (epoll_ctl(epollfd_, EPOLL_CTL_ADD, listenfd_, &ev) == -1) {
        perror("epoll_ctl: listen_sock");
        exit(EXIT_FAILURE);
    }
}

void MarketServer::HandleNewConnection() {
    int sockfd, rc;
    struct sockaddr_in cli_addr;
    socklen_t clilen = sizeof(cli_addr);

    sockfd = accept(listenfd_, (struct sockaddr *) &cli_addr, &clilen);
    if (sockfd == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return;
        } else {
            perror("accept");
            return;
        }
    }
    printf("New connection accepted, fd: %d\n", sockfd);

    int flag = 1;
    rc = setsockopt(sockfd, IPPROTO_TCP, TCP_NODELAY, &flag, sizeof(int));
    if (rc < 0) {
        error("setsockopt");
    }

    ev.events = EPOLLIN | EPOLLET;
    ev.data.fd = sockfd;
    if (epoll_ctl(epollfd_, EPOLL_CTL_ADD, sockfd, &ev) == -1) {
        error("epoll_ctl: conn_sock");
    }
}

void MarketServer::HandleTCPMessage(int client_fd) {

    // TODO(b/0012): Optimize this memset and just append \0 at the end in recv_all.
    memset(buffer, 0, 256);

    int len = recv_all(client_fd, buffer);
    if (len > 0) {
        HandleOrderOperation(client_fd, buffer);
        return;
    }

    if (len == 0) {
        std::cout << "Closing connection on fd: " << client_fd << std::endl;
        if (epoll_ctl(epollfd_, EPOLL_CTL_DEL, client_fd, NULL) == -1) {
            error("epoll_ctl: conn_sock");
        }
        close(client_fd);
    } else {
        perror("recv_all");
    }

}

void MarketServer::HandleOrderOperation(int client_fd, void *buf) {
    Order order;
    memcpy(&order, buffer + 1, sizeof(order));

    switch (buffer[0]) {
    case 0: // Add Order
        matching_engine_.AddOrder(order);
        std::cout << "Added order: " << order << std::endl;
        break;
    case 1: // Cancel Order
        if (matching_engine_.CancelOrder(order.id)) {
            std::cout << "Canceled order with ID: " << order.id << std::endl;
        } else {
            std::cout << "Order with ID " << order.id << " not found for cancellation." << std::endl;
        }
        break;
    case 2: // Modify Order
        if (matching_engine_.ModifyOrder(order)) {
            std::cout << "Modified order: " << order << std::endl;
        } else {
            std::cout << "Order with ID " << order.id << " not found for modification." << std::endl;
        }
        break;
    default:
        printf("Unknown operation code: %d\n", buffer[0]);
        return;
    }

    printf("Here is the message: %s\n",buffer);
    int len = send_all(client_fd,"ACK",3);
    if (len < 0) error("ERROR writing to socket");
}
