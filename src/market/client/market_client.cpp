#include "market_client.h"

#include <iostream>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#include <arpa/inet.h>
#include <netdb.h> 
#include <netinet/in.h>
#include <sys/types.h>
#include <sys/socket.h>

#include "market/common/common.h"
#include "tools/log/log.h"

char send_buffer[sizeof(Order) + 1];
char book_buffer[2048*4];

namespace {

    void DeserializeBook(void *buf) {
        uint32_t count = 0;
        size_t order_memsize = sizeof(Order);
        char* read_ptr = (char *)buf;

        memcpy(&count, read_ptr, sizeof(count));
        read_ptr += sizeof(count);
        std::cout << "Bids (" << count << " orders):" << std::endl;
        for (uint32_t i = 0; i < count; ++i) {
            Order order;
            memcpy(&order, read_ptr, order_memsize);
            read_ptr += order_memsize;
            std::cout << order << std::endl;
        }
        memcpy(&count, read_ptr, sizeof(count));
        read_ptr += sizeof(count);
        std::cout << "Asks (" << count << " orders):" << std::endl;
        for (uint32_t i = 0; i < count; ++i) {
            Order order;
            memcpy(&order, read_ptr, order_memsize);
            read_ptr += order_memsize;
            std::cout << order << std::endl;
        }
    }
} // namespace

void MarketClient::Connect(const char* address, int port) {
    struct sockaddr_in serv_addr;
    struct hostent *server;
    int retries = 5;
    int delay = 1;

    for (int attempt = 1; attempt <= retries; ++attempt) {
        tcp_sockfd_ = socket(AF_INET, SOCK_STREAM, 0);
        if (tcp_sockfd_ < 0) {
            error("ERROR opening socket");
        }

        server = gethostbyname(address);
        if (server == NULL) {
            fprintf(stderr, "ERROR, no such host\n");
            exit(0);
        }

        memset((char*)&serv_addr, 0, sizeof(serv_addr));
        serv_addr.sin_family = AF_INET;
        memcpy((char*)server->h_addr, (char*)&serv_addr.sin_addr.s_addr, server->h_length);
        serv_addr.sin_port = htons(port);

        if (connect(tcp_sockfd_, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) == 0) {
            std::cout << "Connected to server on attempt " << attempt << std::endl;
            SendID();
            return;
        }

        std::cerr << "Connection attempt " << attempt << " failed. Retrying in " << delay << " seconds..." << std::endl;
        close(tcp_sockfd_);
        sleep(delay);
    }
    error("ERROR connecting after multiple attempts");
}

void MarketClient::Disconnect() {
    close(tcp_sockfd_);
}

void MarketClient::SendID() {
    int len = send_all(tcp_sockfd_, &id_, sizeof(id_));
    if (len < 0) error("ERROR writing to socket");
}

uint64_t MarketClient::SendOrder(const Order& order) {
    uint64_t order_id;

    // TODO(b/0010): Add these constants somewhere.

    send_buffer[0] = 0;
    memcpy(send_buffer + 1, &order, sizeof(order));
    int len = send_all(tcp_sockfd_, send_buffer, sizeof(send_buffer));
    if (len < 0) {
        error("ERROR writing to socket");
    }

    // TODO(b/0009): Handle server response accordingly for failure or success.

    memset(send_buffer, 0, sizeof(send_buffer));
    len = recv_all(tcp_sockfd_, send_buffer);
    if (len < 0) {
        error("ERROR reading from socket");
    }
    memcpy(&order_id, send_buffer, sizeof(order_id));
    return order_id;
}

bool MarketClient::CancelOrder(uint64_t order_id) {
    bool res;
    send_buffer[0] = 1;
    memcpy(send_buffer + 1, &order_id, sizeof(order_id));
    int len = send_all(tcp_sockfd_, send_buffer, sizeof(send_buffer));
    if (len < 0) {
        error("ERROR writing to socket");
    }

    memset(send_buffer, 0, sizeof(send_buffer));
    len = recv_all(tcp_sockfd_, send_buffer);
    if (len < 0) {
        error("ERROR reading from socket");
    }
    memcpy(&res, send_buffer, sizeof(res));
    return res;
}

uint64_t MarketClient::ModifyOrder(const Order& order) {
    uint64_t order_id;
    send_buffer[0] = 2;
    memcpy(send_buffer + 1, &order, sizeof(order));
    int len = send_all(tcp_sockfd_, send_buffer, sizeof(send_buffer));
    if (len < 0) {
        error("ERROR writing to socket");
    }

    memset(send_buffer, 0, sizeof(send_buffer));
    len = recv_all(tcp_sockfd_, send_buffer);
    if (len < 0) {
        error("ERROR reading from socket");
    }
    memcpy(&order_id, send_buffer, sizeof(order_id));
    return order_id;
}

void MarketClient::SubscribeToBook(const char* address, int port) {
    if (subscribed_to_book_) {
        LOG_ERROR("Already subscribed to book.");
        return;
    }

    ConnectToMulticast(address, port);
    subscribed_to_book_ = true;
    multicast_thread_ = std::thread([this]() {
        while (subscribed_to_book_) {
            {
                ListenMulticastBook();
            }
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    });
}

void MarketClient::UnsubscribeFromBook() {
    subscribed_to_book_ = false;
    if (multicast_thread_.joinable()) {
        multicast_thread_.join();
    }
    close(multicast_fd_);
}

void MarketClient::ConnectToMulticast(const char* address, int port) {
    multicast_fd_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (multicast_fd_ < 0) {
        LOG_PERROR("ERROR opening UDP socket for multicast");
        exit(EXIT_FAILURE);
    }
    if (kUseLoopbackFlag) {
        int opt = 1;
        if (setsockopt(multicast_fd_, SOL_SOCKET, SO_REUSEADDR, &opt,
                       sizeof(opt)) < 0) {
            LOG_PERROR("ERROR setting SO_REUSEADDR");
            exit(EXIT_FAILURE);
        }
    }

    struct sockaddr_in multicast_addr;
    memset(&multicast_addr, 0, sizeof(multicast_addr));
    multicast_addr.sin_family = AF_INET;
    multicast_addr.sin_port = htons(port);
    multicast_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(multicast_fd_, (struct sockaddr*)&multicast_addr,
        sizeof(multicast_addr)) < 0) {
        LOG_PERROR("ERROR on binding multicast socket");
        exit(EXIT_FAILURE);
    }

    struct ip_mreq multicast_request;
    multicast_request.imr_multiaddr.s_addr = inet_addr(address);
    multicast_request.imr_interface.s_addr = htonl(INADDR_ANY);
    LOG_DEBUG("Joining multicast group");

    if (setsockopt(multicast_fd_, IPPROTO_IP, IP_ADD_MEMBERSHIP,
                   &multicast_request, sizeof(multicast_request)) < 0) {
        LOG_PERROR("ERROR joining multicast group");
        exit(EXIT_FAILURE);
    } else {
        LOG_DEBUG("Successfully joined multicast group");
    }
}

void MarketClient::ListenMulticastBook() {
    int len = recvfrom(multicast_fd_, book_buffer, sizeof(book_buffer), 0,
                       nullptr, nullptr);
    if (len > 0) {
        DeserializeBook(book_buffer);
    } else {
        LOG_PERROR("ERROR receiving multicast book");
    }
}
