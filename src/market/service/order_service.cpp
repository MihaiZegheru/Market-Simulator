#include "market/service/order_service.h"

#include <cstring>
#include <cctype>

#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <sys/epoll.h>
#include <sys/types.h> 

#include "tools/log/log.h"
#include "market/common/common.h"

namespace marketserver {
namespace {

constexpr size_t kMaxEvents = 10;
struct epoll_event ev, events[kMaxEvents];
} // namespace


void OrderService::Start() {
    epoll_fd_ = epoll_create1(0);
    if (epoll_fd_ == -1) {
        LOG_PERROR("epoll_create1");
        exit(EXIT_FAILURE);
    }

    listen_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd_ < 0) {
        LOG_PERROR("socket");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in serv_addr;
    memset((char *)&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(port_);

    if (bind(listen_fd_, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        LOG_PERROR("bind");
        close(listen_fd_);
        exit(EXIT_FAILURE);
    }

    if (listen(listen_fd_, SOMAXCONN) < 0) {
        LOG_PERROR("listen");
        close(listen_fd_);
        exit(EXIT_FAILURE);
    }

    ev.events = EPOLLIN;
    ev.data.fd = listen_fd_;
    if (epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, listen_fd_, &ev) == -1) {
        LOG_PERROR("epoll_ctl: listen_sock");
        close(listen_fd_);
        exit(EXIT_FAILURE);
    }

    LOG_INFO("Order Service started on port " + std::to_string(port_));
    is_running_ = true;

    // TODO(b/0016): Add a pipe to send stop signal to epoll_wait.

    while (is_running_) {
        int nfds = epoll_wait(epoll_fd_, events, kMaxEvents, -1);
        if (nfds == -1) {
            LOG_PERROR("epoll_wait");
            break;
        }
        for (int i = 0; i < nfds; ++i) {
            if (events[i].data.fd == listen_fd_) {
                AcceptAndRegisterClient();
            } else {
                HandleClientMessage(events[i].data.fd);
            }
        }
    }
}

void OrderService::Stop() {
    if (!is_running_) {
        LOG_ERROR("Order Service is not running.");
        return;
    }
    is_running_ = false;
    close(epoll_fd_);
    close(listen_fd_);
    LOG_INFO("Order Service stopped.");
}

void OrderService::AcceptAndRegisterClient() {
    struct sockaddr_in cli_addr;
    socklen_t clilen = sizeof(cli_addr);

    int client_fd = accept(listen_fd_, (struct sockaddr *)&cli_addr, &clilen);
    if (client_fd == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return;
        } else {
            LOG_PERROR("accept");
            return;
        }
    }

    uint32_t client_id;
    char buffer[sizeof(client_id)];
    int len = recv_all(client_fd, buffer);
    if (len < 0) {
        LOG_PERROR("AcceptAndRegisterClient: error reading from socket");
        close(client_fd);
        return;
    }
    memcpy(&client_id, buffer, sizeof(client_id));

    LOG_INFO("Accepted new connection from client ID: " + std::to_string(client_id));

    int flag = 1;
    if (setsockopt(client_fd, IPPROTO_TCP, TCP_NODELAY, &flag, sizeof(flag)) < 0) {
        LOG_PERROR("AcceptAndRegisterClient: setsockopt(TCP_NODELAY) failed - Connection refused");
        close(client_fd);
        return;
    }

    ev.events = EPOLLIN | EPOLLET;
    ev.data.fd = client_fd;
    if (epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, client_fd, &ev) == -1) {
        LOG_PERROR("epoll_ctl: conn_sock");
        close(client_fd);
        return;
    }

    auto [it, inserted] = clients_.emplace(client_id, client_fd);
    if (inserted) {
        LOG_INFO("Registered new client with ID: " + std::to_string(client_id) +
                 " on fd: " + std::to_string(client_fd));
    } else {
        it->second = client_fd;
        LOG_INFO("Client with ID: " + std::to_string(client_id) +
                 " already registered. Updating fd to: " + std::to_string(client_fd));
    }
}

void OrderService::HandleClientMessage(int client_fd) {
    char buffer[256];
    memset(buffer, 0, sizeof(buffer));

    int len = recv_all(client_fd, buffer);
    if (len > 0) {
        switch (buffer[0]) {
        case 0: { // New Order
            Order order;
            memcpy(&order, buffer + 1, sizeof(order));
            ProcessNewOrder(client_fd, order);
            break;
        }
        case 1: { // Cancel Order
            uint64_t order_id;
            memcpy(&order_id, buffer + 1, sizeof(order_id));
            ProcessCancelOrder(client_fd, order_id);
            break;
        }
        case 2: { // Modify Order
            Order order;
            memcpy(&order, buffer + 1, sizeof(order));
            ProcessModifyOrder(client_fd, order);
            break;
        }
        default:
            LOG_INFO("Unknown operation code received: " + std::to_string(buffer[0]));
            return;
        }
        return;
    }

    if (len == 0) {
        LOG_INFO("Client on fd: " + std::to_string(client_fd) + " disconnected.");
        if (epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, client_fd, NULL) == -1) {
            LOG_PERROR("epoll_ctl: conn_sock");
            exit(EXIT_FAILURE);
        }
        close(client_fd);
    } else {
        LOG_PERROR("ERROR reading from socket");
    }
}

void OrderService::ProcessNewOrder(int client_fd, const Order& order) {
    uint64_t ans = matching_engine_.AddOrder(order);
    if (ans == 0) {
        LOG_ERROR("ProcessNewOrder: Failed to add order.");
    } else {
        LOG_INFO("ProcessNewOrder: Added order with ID: " + std::to_string(ans));
        LOG_DEBUG("Add order: " + std::to_string(ans) +
        " Price: " + std::to_string(order.price) +
        " Qty: " + std::to_string(order.quantity) +
        " Side: " + (order.side == kSideBuy ? "Buy" : "Sell"));
    }
    int len = send_all(client_fd, &ans, sizeof(ans));
    if (len < 0) {
        LOG_PERROR("ProcessNewOrder: error writing to socket");
        return;
    }  
}

void OrderService::ProcessCancelOrder(int client_fd, uint64_t order_id) {
    bool ans = matching_engine_.CancelOrder(order_id);
    if (!ans) {
        LOG_ERROR("ProcessCancelOrder: Failed to cancel order ID: " + std::to_string(order_id));
    } else {
        LOG_INFO("ProcessCancelOrder: Canceled order with ID: " + std::to_string(order_id));
    }
    int len = send_all(client_fd, &ans, sizeof(ans));
    if (len < 0) {
        LOG_PERROR("ProcessCancelOrder: error writing to socket");
        return;
    }
}

void OrderService::ProcessModifyOrder(int client_fd, const Order& order) {
    uint64_t ans = matching_engine_.ModifyOrder(order);
    if (ans == 0) {
        LOG_ERROR("ProcessModifyOrder: Failed to modify order ID: " + std::to_string(order.id));
    } else {
        LOG_INFO("ProcessModifyOrder: Modified order. New ID: " + std::to_string(ans));
    }
    int len = send_all(client_fd, &ans, sizeof(ans));
    if (len < 0) {
        LOG_PERROR("ProcessModifyOrder: error writing to socket");
        return;
    }
}
} // namespace marketserver
