#include "market_client.h"

#include <iostream>

#include "tools/log/log.h"

namespace marketclient {

void MarketClient::Run() {
    book_listener_agent_.SubscribeToBook("239.0.0.1", 12345);

    order_agent_.Connect("127.0.0.1", 8080);

    uint64_t order_id = order_agent_.SendOrder(Order{100.5, 1, 10, kSideBuy});
    std::cout << "Order ID received from server: " << order_id << std::endl;

    bool canceled = order_agent_.CancelOrder(order_id);
    std::cout << "Order canceled: " << (canceled ? "Yes" : "No") << std::endl;

    uint64_t modified_order_id = order_agent_.ModifyOrder(Order{101.0, order_id, 15, kSideBuy});
    if (modified_order_id != 0) {
        std::cout << "Order modified. New Order ID: " << modified_order_id << std::endl;
    } else {
        std::cout << "Order modification failed." << std::endl;
    }

    order_id = order_agent_.SendOrder(Order{100.5, 1, 10, kSideSell});
    order_id = order_agent_.SendOrder(Order{100.5, 1, 10, kSideSell});

    order_id = order_agent_.SendOrder(Order{100.5, 1, 10, kSideBuy});
    std::cout << "Order ID received from server: " << order_id << std::endl;
    modified_order_id = order_agent_.ModifyOrder(Order{101.0, order_id, 15, kSideBuy});
    if (modified_order_id != 0) {
        std::cout << "Order modified. New Order ID: " << modified_order_id << std::endl;
    } else {
        std::cout << "Order modification failed." << std::endl;
    }

    book_listener_agent_.UnsubscribeFromBook();
    order_agent_.Disconnect();
}
} // namespace marketclient
