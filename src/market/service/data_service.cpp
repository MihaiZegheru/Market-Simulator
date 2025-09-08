#include "market/service/data_service.h"

#include <cctype>
#include <cstring>

#include <netinet/tcp.h>
#include <sys/epoll.h>
#include <sys/types.h> 

#include "market/common/common.h"
#include "tools/log/log.h"

void DataService::Start() {
    multicast_fd_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (multicast_fd_ < 0) {
        LOG_PERROR("ERROR opening UDP socket for multicast");
        return;
    }

    if (kUseLoopbackFlag) {
        int opt = 1;
        if (setsockopt(multicast_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
            LOG_PERROR("ERROR setting SO_REUSEADDR");
            exit(EXIT_FAILURE);
        }
    }

    memset((char *) &multicast_addr_, 0, sizeof(multicast_addr_));
    multicast_addr_.sin_family = AF_INET;
    multicast_addr_.sin_port = htons(port_); // TODO: Add these constants smhr
    inet_pton(AF_INET, "239.0.0.1", &multicast_addr_.sin_addr);

    is_running_ = true;
    book_multicast_thread_ = std::thread([this]() {
        while (is_running_) {
            MulticastOrderBook();
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    });
}

void DataService::Stop() {
    is_running_ = false;
    if (book_multicast_thread_.joinable()) {
        book_multicast_thread_.join();
    }
    close(multicast_fd_);
}


namespace {

    char book_buffer[2048*4];

    int SerializeBook(const std::map<double, OrderQueue, std::greater<double>>& bids,
                       const std::map<double, OrderQueue, std::less<double>>& asks,
                       void* buf) {
        size_t order_memsize = sizeof(Order);
        uint32_t count = 0;
        char* asks_count_ptr;
        char* write_ptr = ((char *)buf) + sizeof(count);

        for (const auto& [key, orders] : bids) {
            for (const auto& order : orders) {
                count++;
                memcpy(write_ptr, &order, order_memsize);
                write_ptr += order_memsize;
            }
        }
        memcpy(((char *)buf), &count, sizeof(count));
        
        count = 0;
        asks_count_ptr = write_ptr;
        write_ptr += sizeof(count);
        for (const auto& [key, orders] : asks) {
            for (const auto& order : orders) {
                count++;
                memcpy(write_ptr, &order, order_memsize);
                std::cout << *(Order *)write_ptr << std::endl;
                write_ptr += order_memsize;
            }
        }
        memcpy(asks_count_ptr, &count, sizeof(count));  
        return write_ptr - (char *)buf;  
    }    
} // namespace

void DataService::MulticastOrderBook() {
    {
        std::lock_guard<std::mutex> engine_lock(matching_engine_.engine_mutex_);
        int len = SerializeBook(matching_engine_.GetBids(), matching_engine_.GetAsks(), book_buffer);
        len = sendto(multicast_fd_, book_buffer, len, 0,
                     (struct sockaddr*)&multicast_addr_, sizeof(multicast_addr_));
        if (len < 0) {
            LOG_PERROR("ERROR sending multicast message " + std::to_string(len));
        } else {
            LOG_INFO("Multicast message sent, bytes: " + std::to_string(len));
        }
    }
}
