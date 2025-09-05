#ifndef MARKERT_SERVER_H__
#define MARKERT_SERVER_H__

#include <cctype>
#include <map>
#include <mutex>
#include <thread>

#include <netinet/in.h>

#include "market/matching_engine/matching_engine.h"

class MarketServer {
public:
    MarketServer() {}
    ~MarketServer();

    void Start(int tcp_port, int multicast_port);
    void Stop();

private:
    void InitializeTCPSockets(int port);
    void HandleNewTCPConnection();
    void HandleTCPMessage(int client_fd);

    void InitializeMulticastUDPSocket(int port);

    // Accepts and registers new clients.
    void AcceptAndRegisterClient(uint32_t client_id, int client_fd);

    // Handle order operations based on the first byte of the message.
    // 0 - Add Order
    // 1 - Cancel Order
    // 2 - Modify Order
    void HandleOrderOperation(int client_fd, void *buf);

    // Multicast the current order book to all clients.
    void MulticastOrderBook();

private:
    int listenfd_;
    int epollfd_;
    bool running_;
    MatchingEngine matching_engine_;
    
    int multicast_fd_;
    struct sockaddr_in multicast_addr_;
    std::thread multicast_thread_; 

    // Map of client IDs to their socket fds.
    std::map<uint32_t, int> clients_;
};

#endif // MARKERT_SERVER_H__
