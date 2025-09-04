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
#include "tools/log/log.h"

#define MAX_EVENTS 10

struct epoll_event ev, events[MAX_EVENTS];
char buffer[256];

MarketServer::~MarketServer() {
    Stop();
}

void MarketServer::Start(int port) {
    InitializeSockets(port);
    
    LOG_INFO("Market server is running on port 8080");

    running_ = true;

    listen(listenfd_, 5);

    while(running_) {
        int nfds = epoll_wait(epollfd_, events, MAX_EVENTS, -1);
        if (nfds == -1) {
            error("epoll_wait");
        }

        for (int i = 0; i < nfds; ++i) {
            if (events[i].data.fd == listenfd_) {
                HandleNewTCPConnection();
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

void MarketServer::HandleNewTCPConnection() {
    int sockfd, len;
    uint32_t client_id;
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

    len = recv_all(sockfd, buffer);
    if (len < 0) error("ERROR reading from socket");
    memcpy(&client_id, buffer, sizeof(client_id));

    printf("New connection accepted, fd: %d\n", sockfd);

    AcceptAndRegisterClient(client_id, sockfd);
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

void MarketServer::AcceptAndRegisterClient(uint32_t client_id, int client_fd) {
    int flag = 1;
    int rc = setsockopt(client_fd, IPPROTO_TCP, TCP_NODELAY, &flag, sizeof(int));
    if (rc < 0) {
        error("setsockopt: disable Nagle");
    }

    ev.events = EPOLLIN | EPOLLET;
    ev.data.fd = client_fd;
    if (epoll_ctl(epollfd_, EPOLL_CTL_ADD, client_fd, &ev) == -1) {
        error("epoll_ctl: conn_sock");
    }

    auto it = clients_.find(client_id);
    if (it == clients_.end()) {
        clients_.insert({client_id, client_fd});
        std::cout << "Registered new client with ID: " << client_id << 
                     " on fd: " << client_fd << std::endl;
    } else {
        it->second = client_fd;
        std::cout << "Client with ID: " << client_id <<
                     " already registered. Updating fd to: " << client_fd <<
                     std::endl;
    }
}

void MarketServer::HandleOrderOperation(int client_fd, void *buf) {
    Order order;
    uint64_t order_id;

    int ans = 0;
    switch (buffer[0]) {
    case 0: // Add Order
        memcpy(&order, buffer + 1, sizeof(order));
        ans = matching_engine_.AddOrder(order);
        std::cout << "Added order: " << order << std::endl;
        break;
    case 1: // Cancel Order
        memcpy(&order_id, buffer + 1, sizeof(order_id));
        ans = matching_engine_.CancelOrder(order_id);
        if (ans) {
            std::cout << "Canceled order with ID: " << order_id << std::endl;
        } else {
            std::cout << "Order with ID " << order_id << " not found for cancellation." << std::endl;
        }
        break;
    case 2: // Modify Order
        memcpy(&order, buffer + 1, sizeof(order));
        ans = matching_engine_.ModifyOrder(order);
        if (ans) {
            std::cout << "Modified order: " << order << std::endl;
        } else {
            std::cout << "Order with ID " << order.id << " not found for modification." << std::endl;
        }
        break;
    default:
        printf("Unknown operation code: %d\n", buffer[0]);
        return;
    }

    std::cout << "Sending response: " << ans << " to fd: " << client_fd << std::endl;
    int len = send_all(client_fd, &ans, sizeof(ans));
    if (len < 0) error("ERROR writing to socket");
}
