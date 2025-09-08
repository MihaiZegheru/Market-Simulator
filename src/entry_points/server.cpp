#include "market/server/market_server.h"
#include "tools/log/log.h"

int main() {
    log::Logger::GetInstance().SetLogFile("../logs/server_logs.log");

    marketserver::MarketServer server;

    server.Start();
    server.Stop();
    
    return 0;
}
