#include "market/server/market_server.h"

int main() {
    MarketServer server;

    server.Start(8080);
    server.Stop();
    
    return 0;
}
