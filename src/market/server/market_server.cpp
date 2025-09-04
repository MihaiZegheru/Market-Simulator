#include "market_server.h"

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

    listen(listenfd_, 5);
    
    running_ = true;
    while(running_) {
        int nfds = epoll_wait(epollfd_, events, MAX_EVENTS, -1);
        if (nfds == -1) {
            LOG_PERROR("epoll_wait");
            exit(EXIT_FAILURE);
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
    LOG_INFO("Stopping market server");
    running_ = false;
    close(listenfd_);
    close(epollfd_);
}

void MarketServer::InitializeSockets(int port) {
    struct sockaddr_in serv_addr;

    listenfd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd_ < 0) {
        LOG_PERROR("ERROR opening socket");
        exit(EXIT_FAILURE);
    }
    memset((char *) &serv_addr, 0, sizeof(serv_addr));

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(port);
    if (bind(listenfd_, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) < 0) {
        LOG_PERROR("ERROR on binding");
        exit(EXIT_FAILURE);
    }

    epollfd_ = epoll_create1(0);
    if (epollfd_ == -1) {
        LOG_PERROR("epoll_create1");
        exit(EXIT_FAILURE);
    }
    ev.events = EPOLLIN;
    ev.data.fd = listenfd_;
    if (epoll_ctl(epollfd_, EPOLL_CTL_ADD, listenfd_, &ev) == -1) {
        LOG_PERROR("epoll_ctl: listen_sock");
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
            LOG_PERROR("accept");
            return;
        }
    }

    len = recv_all(sockfd, buffer);
    if (len < 0) {
        LOG_PERROR("ERROR reading from socket");
        return;
    }
    memcpy(&client_id, buffer, sizeof(client_id));

    LOG_INFO("Accepted new connection from client ID: " + std::to_string(client_id));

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
        LOG_INFO("Client on fd: " + std::to_string(client_fd) + " disconnected.");
        if (epoll_ctl(epollfd_, EPOLL_CTL_DEL, client_fd, NULL) == -1) {
            LOG_PERROR("epoll_ctl: conn_sock");
            exit(EXIT_FAILURE);
        }
        close(client_fd);
    } else {
        LOG_PERROR("ERROR reading from socket");
    }

}

void MarketServer::AcceptAndRegisterClient(uint32_t client_id, int client_fd) {
    int flag = 1;
    int rc = setsockopt(client_fd, IPPROTO_TCP, TCP_NODELAY, &flag, sizeof(int));
    if (rc < 0) {
        LOG_PERROR("setsockopt(TCP_NODELAY) failed - Connection refused");
        close(client_fd);
        return;
    }

    ev.events = EPOLLIN | EPOLLET;
    ev.data.fd = client_fd;
    if (epoll_ctl(epollfd_, EPOLL_CTL_ADD, client_fd, &ev) == -1) {
        LOG_PERROR("epoll_ctl: conn_sock");
        close(client_fd);
        return;
    }

    auto it = clients_.find(client_id);
    if (it == clients_.end()) {
        clients_.insert({client_id, client_fd});
        LOG_INFO("Registered new client with ID: " + std::to_string(client_id) +
                 " on fd: " + std::to_string(client_fd));
    } else {
        it->second = client_fd;
        LOG_INFO("Client with ID: " + std::to_string(client_id) +
                 " already registered. Updating fd to: " + std::to_string(client_fd));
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
        LOG_INFO("Add order: " + std::to_string(order.id));
        break;
    case 1: // Cancel Order
        memcpy(&order_id, buffer + 1, sizeof(order_id));
        ans = matching_engine_.CancelOrder(order_id);
        if (ans) {
            LOG_INFO("Cancel order: " + std::to_string(order_id));
        } else {
            LOG_INFO("Cancel order: not found: " + std::to_string(order_id));
        }
        break;
    case 2: // Modify Order
        memcpy(&order, buffer + 1, sizeof(order));
        ans = matching_engine_.ModifyOrder(order);
        if (ans) {
            LOG_INFO("Modify order: " + std::to_string(order.id));
        } else {
            LOG_INFO("Modify order: not found: " + std::to_string(order.id));
        }
        break;
    default:
        LOG_INFO("Unknown operation code received: " + std::to_string(buffer[0]));
        return;
    }

    int len = send_all(client_fd, &ans, sizeof(ans));
    if (len < 0) error("ERROR writing to socket");
}
