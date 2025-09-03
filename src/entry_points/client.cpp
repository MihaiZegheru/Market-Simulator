#include <iostream>

#include "market/client/market_client.h"
#include "market/common/structures.h"

int main() {
    MarketClient client(1);
    client.Connect("127.0.0.1", 8080);

    uint64_t order_id = client.SendOrder(Order{100.5, 1, 10, kSideBuy});
    std::cout << "Order ID received from server: " << order_id << std::endl;

    client.Disconnect();
    return 0;
}
