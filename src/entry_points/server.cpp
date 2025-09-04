#include "market/server/market_server.h"
#include "tools/log/log.h"

int main() {
    // Log::Logger::GetInstance().SetLogFile("../logs/server_logs.log");

    MarketServer server;

    server.Start(8080, 12345);
    server.Stop();
    
    return 0;
}
