#include "market_server.h"

#include "tools/log/log.h"

namespace marketserver {

void MarketServer::Start() {
    if (is_running_) {
        LOG_ERROR("MarketServer is already running.");
        return;
    }
    
    data_service_.Start();
    order_service_.Start();

    is_running_ = true;
}

void MarketServer::Stop() {
    if (!is_running_) {
        LOG_ERROR("MarketServer is not running.");
        return;
    }
    order_service_.Stop();
    data_service_.Stop();

    LOG_INFO("Stopping market server");
    is_running_ = false;
}
} // namespace marketserver
