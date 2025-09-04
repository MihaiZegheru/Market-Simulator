#include <iostream>

#include "market/client/market_client.h"
#include "market/common/structures.h"

int main() {
    MarketClient client(1);
    client.ReceiveBook();

    // return 0;
    client.Connect("127.0.0.1", 8080);

    uint64_t order_id = client.SendOrder(Order{100.5, 1, 10, kSideBuy});
    std::cout << "Order ID received from server: " << order_id << std::endl;

    client.ReceiveBook();

    bool canceled = client.CancelOrder(order_id);
    std::cout << "Order canceled: " << (canceled ? "Yes" : "No") << std::endl;

    uint64_t modified_order_id = client.ModifyOrder(Order{101.0, order_id, 15, kSideBuy});
    if (modified_order_id != 0) {
        std::cout << "Order modified. New Order ID: " << modified_order_id << std::endl;
    } else {
        std::cout << "Order modification failed." << std::endl;
    }

    client.ReceiveBook();
    order_id = client.SendOrder(Order{100.5, 1, 10, kSideSell});
    order_id = client.SendOrder(Order{100.5, 1, 10, kSideSell});
    order_id = client.SendOrder(Order{100.5, 1, 10, kSideSell});
    order_id = client.SendOrder(Order{100.5, 1, 10, kSideSell});
    client.ReceiveBook();
    order_id = client.SendOrder(Order{100.5, 1, 10, kSideBuy});
    std::cout << "Order ID received from server: " << order_id << std::endl;
    modified_order_id = client.ModifyOrder(Order{101.0, order_id, 15, kSideBuy});
    if (modified_order_id != 0) {
        std::cout << "Order modified. New Order ID: " << modified_order_id << std::endl;
    } else {
        std::cout << "Order modification failed." << std::endl;
    }

    client.ReceiveBook();

    client.Disconnect();
    return 0;
}
