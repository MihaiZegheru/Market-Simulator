#ifndef MARKERT_SERVER_H__
#define MARKERT_SERVER_H__

#include "market/matching_engine/matching_engine.h"
#include "market/service/order_service.h"
#include "market/service/data_service.h"

namespace marketserver {
namespace {

constexpr int kDefaultOrderServicePort = 8080;
constexpr int kDefaultDataServicePort = 12345;
} // namespace

class MarketServer {
public:
    inline MarketServer() : is_running_(false) {}
    // Destructor ensures proper cleanup by stopping the server.
    inline ~MarketServer() { is_running_ ? Stop() : void(); }

    // Start the market server, including order and data services.
    void Start();
    // Stop the market server gracefully.
    void Stop();
private:
    OrderService order_service_{8080, matching_engine_};
    DataService data_service_{12345, matching_engine_};
    
    MatchingEngine matching_engine_;

    bool is_running_;
};
} // namespace marketserver

#endif // MARKERT_SERVER_H__
