#ifndef MARKET_SERVICE_ORDER_SERVICE_H__
#define MARKET_SERVICE_ORDER_SERVICE_H__

#include <cctype>
#include <map>

#include "market/matching_engine/matching_engine.h"

namespace marketserver {

class OrderService {
public:
    OrderService(int port, MatchingEngine& matching_engine) :
            port_(port),
            matching_engine_(matching_engine),
            is_running_(false) {}
    // Destructor ensures proper cleanup by stopping the service.
    inline ~OrderService() { is_running_ ? Stop() : void(); }

    // Start the order service to listen for incoming order requests.
    void Start();
    // Stop the order service gracefully.
    void Stop();
private:
    // Accepts and registers new or older clients.
    void AcceptAndRegisterClient();
    // Handle messages from clients.
    void HandleClientMessage(int client_fd);

    // Processes a new order request from a client.
    // Will send back the order ID or 0 on failure.
    void ProcessNewOrder(int client_fd, const Order& order);
    // Processes a cancel order request from a client.
    // Will send back true on success, false on failure.
    void ProcessCancelOrder(int client_fd, uint64_t order_id);
    // Processes a modify order request from a client.
    // Will send back the new order ID or 0 on failure.
    void ProcessModifyOrder(int client_fd, const Order& order);
private:
    int port_;
    int listen_fd_;
    int epoll_fd_;
    bool is_running_;
    MatchingEngine& matching_engine_;    
    
    // Map of client IDs to their socket fds.
    std::map<uint32_t, int> clients_;
};
} // namespace marketserver

#endif // MARKET_SERVICE_ORDER_SERVICE_H__
