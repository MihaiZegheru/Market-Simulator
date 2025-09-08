#ifndef MARKET_SERVICE_DATA_SERVICE_H__
#define MARKET_SERVICE_DATA_SERVICE_H__

#include <thread>
#include <arpa/inet.h>

#include <market/matching_engine/matching_engine.h>

class DataService {
public:
    DataService(int port, MatchingEngine& matching_engine) :
            port_(port),
            matching_engine_(matching_engine),
            is_running_(false) {}
    // Destructor ensures proper cleanup by stopping the service.
    inline ~DataService() { is_running_ ? Stop() : void(); }

    // Start the data service to multicast order book updates.
    void Start();
    // Stop the data service gracefully.
    void Stop();
private:
    // Multicast the current order book to all subscribed clients.
    void MulticastOrderBook();
private:
    int port_;
    int multicast_fd_;
    struct sockaddr_in multicast_addr_;
    bool is_running_;
    std::thread book_multicast_thread_;

    MatchingEngine& matching_engine_;
};

#endif // MARKET_SERVICE_DATA_SERVICE_H__
