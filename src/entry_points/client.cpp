#include <iostream>

#include "market/client/market_client.h"
#include "market/common/structures.h"

int main() {
    marketclient::MarketClient client(1);
    client.Run();
    return 0;
}
