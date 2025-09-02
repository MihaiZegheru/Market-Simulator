#ifndef COMMMON_H__
#define COMMMON_H__

#include <ostream>
#include <unistd.h>

struct NetworkAddOrder {
    double price;
    uint64_t id;
    uint32_t quantity;
    bool side;
};

inline std::ostream& operator<<(std::ostream& os, const NetworkAddOrder& order) {
    os << "NetworkAddOrder(price=" << order.price
       << ", id=" << order.id
       << ", quantity=" << order.quantity
       << ", side=" << (order.side ? "BUY" : "SELL") << ")";
    return os;
}

int recv_all(int sockfd, const void *buf);
int send_all(int sockfd, const void *buf, size_t len);

#endif // COMMMON_H__
