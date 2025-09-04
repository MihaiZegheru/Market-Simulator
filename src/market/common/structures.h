#ifndef COMMON_STRUCTURES_H_
#define COMMON_STRUCTURES_H_

#include <cstdint>
#include <ostream>

const bool kSideBuy = false;
const bool kSideSell = true;

// TODO(b/00014): Add another Order struct for AddOrder server calls - we don't need to send the ID from client to server.

struct Order {
    double price;
    uint64_t id;
    uint32_t quantity;
    bool side;
};

inline std::ostream& operator<<(std::ostream& os, const Order& order) {
    os << "Order(price=" << order.price
       << ", id=" << order.id
       << ", quantity=" << order.quantity
       << ", side=" << (order.side == kSideBuy ? "BUY" : "SELL") << ")";
    return os;
}

struct Trade {
    uint64_t buy_order_id;
    uint64_t sell_order_id;
    double price;
    uint32_t quantity;

    bool operator ==(const Trade& other) const {
        return buy_order_id == other.buy_order_id &&
               sell_order_id == other.sell_order_id &&
               price == other.price &&
               quantity == other.quantity;
    }
};

inline std::ostream& operator<<(std::ostream& os, const Trade& trade) {
    os << "Trade(buy_order_id=" << trade.buy_order_id
       << ", sell_order_id=" << trade.sell_order_id
       << ", price=" << trade.price
       << ", quantity=" << trade.quantity << ")";
    return os;
}

#endif // COMMON_STRUCTURES_H_
