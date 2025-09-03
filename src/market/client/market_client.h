#ifndef MARKET_CLIENT_H__
#define MARKET_CLIENT_H__

#include "market/common/structures.h"

class MarketClient {
public:
    void Connect(const char* address, int port);
    void Disconnect();

    // TODO(b/0008): Move the order ID generation to the server side and map
    // clients to their orders.

    void SendOrder(const Order& order);
    void CancelOrder(uint64_t order_id);
    void ModifyOrder(const Order& order);

private:
    int tcp_sockfd_;
};

#endif // MARKET_CLIENT_H__
