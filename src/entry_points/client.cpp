#include "market/client/market_client.h"
#include "market/common/structures.h"

int main() {
    MarketClient client(1);
    client.Connect("127.0.0.1", 8080);

    client.SendOrder(Order{100.5, 1, 10, kSideBuy});

    client.Disconnect();
    return 0;
}
