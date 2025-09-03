#ifndef MARKET_CLIENT_H__
#define MARKET_CLIENT_H__

#include <cctype>

#include "market/common/structures.h"

class MarketClient {
public:
    MarketClient(uint32_t id) : id_(id) {}

    void Connect(const char* address, int port);
    void Disconnect();

    // Returns the order ID assigned by the server.
    uint64_t SendOrder(const Order& order);

    void CancelOrder(uint64_t order_id);
    void ModifyOrder(const Order& order);

private:
    void SendID(); 

private:
    int id_;
    int tcp_sockfd_;
};

#endif // MARKET_CLIENT_H__
