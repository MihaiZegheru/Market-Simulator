#include "market/client/market_client.h"

#include <cctype>
#include <cstring>
#include <iostream>
#include <unistd.h>
#include <netdb.h> 

#include "market/common/common.h"
#include "tools/log/log.h"

namespace marketclient {
namespace {

char send_buffer[sizeof(Order) + 1];
} // namespace

void MarketClient::OrderAgent::Connect(const char* address, int port) {
    if (is_connected_) {
        LOG_ERROR("Connect: already connected");
        return;
    }

    struct sockaddr_in serv_addr;
    struct hostent *server;
    int retries = 5;
    int delay = 1;

    for (int i = 1; i <= retries; ++i) {
        sock_fd_ = socket(AF_INET, SOCK_STREAM, 0);
        if (sock_fd_ < 0) {
            LOG_PERROR("Connect: error opening socket: ");
            exit(EXIT_FAILURE);
        }

        server = gethostbyname(address);
        if (server == NULL) {
            LOG_ERROR("Connect: no such host");
            exit(EXIT_FAILURE);
        }

        memset((char*)&serv_addr, 0, sizeof(serv_addr));
        serv_addr.sin_family = AF_INET;
        memcpy((char*)server->h_addr, (char*)&serv_addr.sin_addr.s_addr, server->h_length);
        serv_addr.sin_port = htons(port);

        if (connect(sock_fd_, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) == 0) {
            LOG_INFO("Connected to server at " + std::string(address) + ":" + std::to_string(port));
            RegisterClient();
            is_connected_ = true;
            return;
        }
        LOG_PERROR("Connect: error connecting: ");
        close(sock_fd_);
        sleep(delay);
    }
    LOG_PERROR("Connect: all retries failed: ");
    exit(EXIT_FAILURE);
}

void MarketClient::OrderAgent::Disconnect() {
    if (!is_connected_) {
        LOG_ERROR("Not connected to server.");
        return;
    }
    close(sock_fd_);
    sock_fd_ = -1;
}

void MarketClient::OrderAgent::RegisterClient() {
    int len = send_all(sock_fd_, &client_.id_, sizeof(client_.id_));
    if (len < 0) {
        LOG_PERROR("RegisterClient: error sending client ID: ");
        exit(EXIT_FAILURE);
    }
}

uint64_t MarketClient::OrderAgent::SendOrder(const Order& order) {
    uint64_t order_id;

    // TODO(b/0010): Add these constants somewhere.

    send_buffer[0] = 0;
    memcpy(send_buffer + 1, &order, sizeof(order));
    int len = send_all(sock_fd_, send_buffer, sizeof(send_buffer));
    if (len < 0) {
        LOG_PERROR("SendOrder: error sending order: ");
        return -1;
    }

    // TODO(b/0009): Handle server response accordingly for failure or success.

    memset(send_buffer, 0, sizeof(send_buffer));
    len = recv_all(sock_fd_, send_buffer);
    if (len < 0) {
        LOG_PERROR("SendOrder: error reading response: ");
        return -1;
    }
    memcpy(&order_id, send_buffer, sizeof(order_id));
    return order_id;
}

bool MarketClient::OrderAgent::CancelOrder(uint64_t order_id) {
    bool res;
    send_buffer[0] = 1;
    memcpy(send_buffer + 1, &order_id, sizeof(order_id));
    int len = send_all(sock_fd_, send_buffer, sizeof(send_buffer));
    if (len < 0) {
        LOG_PERROR("CancelOrder: error sending cancel request: ");
        return 0;
    }

    memset(send_buffer, 0, sizeof(send_buffer));
    len = recv_all(sock_fd_, send_buffer);
    if (len < 0) {
        LOG_PERROR("CancelOrder: error reading response: ");
        return 0;
    }
    memcpy(&res, send_buffer, sizeof(res));
    return res;
}

uint64_t MarketClient::OrderAgent::ModifyOrder(const Order& order) {
    uint64_t order_id;
    send_buffer[0] = 2;
    memcpy(send_buffer + 1, &order, sizeof(order));
    int len = send_all(sock_fd_, send_buffer, sizeof(send_buffer));
    if (len < 0) {
        LOG_PERROR("ModifyOrder: error sending modify request: ");
        return -1;
    }

    memset(send_buffer, 0, sizeof(send_buffer));
    len = recv_all(sock_fd_, send_buffer);
    if (len < 0) {
        LOG_PERROR("ModifyOrder: error reading response: ");
        return -1;
    }
    memcpy(&order_id, send_buffer, sizeof(order_id));
    return order_id;
}
} // namespace marketclient
