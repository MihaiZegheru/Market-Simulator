#ifndef MARKET_CLIENT_H__
#define MARKET_CLIENT_H__

#include <cctype>
#include <thread>

#include "market/common/structures.h"

namespace marketclient {

// MarketClient encapsulates the functionality of a market client that can
// connect to a market server, send orders, and subscribe to order book updates. 
class MarketClient {
private:
    // OrderAgent handles the connection to the market server and provides
    // methods to send, cancel, and modify orders.
    // It is declared under the MarketClient class to manipulate the client's
    // data. 
    class OrderAgent {
    public:
        OrderAgent(MarketClient& client) : client_(client),
                                           is_connected_(false) {}
        // Destructor ensures proper cleanup by disconnecting from server.
        inline ~OrderAgent() { is_connected_ ? Disconnect() : void(); }
        
        // Connect to the market server.
        void Connect(const char* address, int port);
        // Disconnect from the market server.
        void Disconnect();
    
        // Returns the order_id assigned by the server.
        uint64_t SendOrder(const Order& order);
        // Return 1 if order was canceled and 0 if there could not be found any
        // matching order ID.
        bool CancelOrder(uint64_t order_id);
        // Return the order_id if order was modified and 0 if there could not be
        // found any matching
        uint64_t ModifyOrder(const Order& order);
    private:
        // Register the client ID with the server after connecting. 
        void RegisterClient();
    private:
        int sock_fd_;
        bool is_connected_;
        MarketClient& client_;
    };

    // BookListenerAgent handles the subscription to the multicast order book
    // feed. It colects book updates and provides them to the MarketClient.
    class BookListenerAgent {
    public:
        BookListenerAgent(MarketClient& client) : client_(client),
                                                  is_subscribed_(false) {}
        // Destructor ensures proper cleanup by unsubscribing client.                                          
        inline ~BookListenerAgent() { is_subscribed_ 
                                        ? UnsubscribeFromBook()
                                        : void(); }

        // Subscribe to the multicast order book feed.
        void SubscribeToBook(const char* address, int port);
        // Unsubscribe from the multicast order book feed.
        void UnsubscribeFromBook();
    private:
        // Connect to the multicast channel.
        void ConnectToMulticastChannel(const char* address, int port);
        // Listen to the multicast order book feed. Should be called on the
        // multicast_thread_.
        void ListenToBook();
    private:
        int sock_fd_;
        std::thread multicast_thread_;
        bool is_subscribed_;
        MarketClient& client_;
    };

public:
    MarketClient(uint32_t id) : id_(id), 
                                order_agent_(*this),
                                book_listener_agent_(*this) {}

    // Main client loop.
    void Run();
private:
    uint32_t id_;

    OrderAgent order_agent_;
    BookListenerAgent book_listener_agent_;
};
} // namespace marketclinet

#endif // MARKET_CLIENT_H__
