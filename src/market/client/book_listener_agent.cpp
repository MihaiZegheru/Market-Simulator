#include "market/client/market_client.h"

#include <cstring>

#include <arpa/inet.h>
#include <unistd.h>

#include "market/common/common.h"
#include "tools/log/log.h"

namespace marketclient {
namespace {

char book_buffer[2048*4];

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

void MarketClient::BookListenerAgent::SubscribeToBook(const char* address, int port) {
    if (sock_fd_ >= 0) {
        LOG_ERROR("Already subscribed to book.");
        return;
    }

    ConnectToMulticastChannel(address, port);
    multicast_thread_ = std::thread([this]() {
        while (sock_fd_ >= 0) {
            {
                ListenToBook();
            }
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    });
}

void MarketClient::BookListenerAgent::UnsubscribeFromBook() {
    if (sock_fd_ < 0) {
        LOG_ERROR("Not subscribed to book.");
        return;
    }
    if (multicast_thread_.joinable()) {
        multicast_thread_.join();
    }
    close(sock_fd_);
    sock_fd_ = -1;
}

void MarketClient::BookListenerAgent::ConnectToMulticastChannel(const char* address, int port) {
    sock_fd_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock_fd_ < 0) {
        LOG_PERROR("ERROR opening UDP socket for multicast");
        exit(EXIT_FAILURE);
    }
    if (kUseLoopbackFlag) {
        int opt = 1;
        if (setsockopt(sock_fd_, SOL_SOCKET, SO_REUSEADDR, &opt,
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

    if (bind(sock_fd_, (struct sockaddr*)&multicast_addr,
        sizeof(multicast_addr)) < 0) {
        LOG_PERROR("ERROR on binding multicast socket");
        exit(EXIT_FAILURE);
    }

    struct ip_mreq multicast_request;
    multicast_request.imr_multiaddr.s_addr = inet_addr(address);
    multicast_request.imr_interface.s_addr = htonl(INADDR_ANY);
    LOG_DEBUG("Joining multicast group");

    if (setsockopt(sock_fd_, IPPROTO_IP, IP_ADD_MEMBERSHIP,
                   &multicast_request, sizeof(multicast_request)) < 0) {
        LOG_PERROR("ERROR joining multicast group");
        exit(EXIT_FAILURE);
    } else {
        LOG_DEBUG("Successfully joined multicast group");
    }
}

void MarketClient::BookListenerAgent::ListenToBook() {
    int len = recvfrom(sock_fd_, book_buffer, sizeof(book_buffer), 0,
                       nullptr, nullptr);
    if (len > 0) {
        DeserializeBook(book_buffer);
    } else {
        LOG_PERROR("ERROR receiving multicast book");
    }
}
} // namespace marketclient
