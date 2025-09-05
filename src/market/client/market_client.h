#ifndef MARKET_CLIENT_H__
#define MARKET_CLIENT_H__

#include <cctype>
#include <thread>

#include "market/common/structures.h"

class MarketClient {
public:
    MarketClient(uint32_t id) : id_(id), subscribed_to_book_(0) {}

    void Connect(const char* address, int port);
    void Disconnect();

    // Returns the order_id assigned by the server.
    uint64_t SendOrder(const Order& order);

    // Return 1 if order was canceled and 0 if there could not be found any
    // matching order ID.
    bool CancelOrder(uint64_t order_id);

    // Return the order_id if order was modified and 0 if there could not be
    // found any matching
    uint64_t ModifyOrder(const Order& order);

    // Subscribe to the multicast order book feed.
    // address - multicast group address
    // port - multicast group port
    void SubscribeToBook(const char* address, int port);

    // Unsubscribe from the multicast order book feed.
    void UnsubscribeFromBook();
    
private:
    void SendID(); 
    void ConnectToMulticast(const char* address, int port);
    void ListenMulticastBook();

private:
    int id_;
    int tcp_sockfd_;

    int multicast_fd_;
    bool subscribed_to_book_;
    std::thread multicast_thread_;
};

#endif // MARKET_CLIENT_H__
