#ifndef MATCHING_ENGINE__
#define MATCHING_ENGINE__

#include <deque>
#include <inttypes.h>
#include <map>
#include <ostream>
#include <vector>

enum class kSide;
struct Order;

using OrderQueue = std::deque<Order>;

// TODO(b/0003): Consider turning to bool for memory efficiency and checks.

enum class kSide {
    UNDEFINED = 0,
    BUY = 1,
    SELL = 2,
};

struct Order {
    double price;
    uint64_t id;
    uint32_t quantity;
    kSide side;
};

inline std::ostream& operator<<(std::ostream& os, const Order& order) {
    os << "Order(price=" << order.price
       << ", id=" << order.id
       << ", quantity=" << order.quantity
       << ", side=" << (order.side == kSide::BUY ? "BUY" :
                       order.side == kSide::SELL ? "SELL" : "UNDEFINED") << ")";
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

class MatchingEngine {
public:
    MatchingEngine() : timestamp_(0) {};

    // TODO(b/0001): Call AddOrder with a callback to return trades.

    // Returns a list of trades executed as a result of adding the order.
    void AddOrder(const Order& new_order);

    // Cancel an existing order by its ID.
    // Returns true if the order was found and canceled, false otherwise.
    bool CancelOrder(uint64_t order_id);

    // Modify an existing order by its ID.
    // Returns true if the order was found and modified, false otherwise.
    //
    // new_order should have the same ID as the existing order. This function
    // does not create a new order; it modifies the existing one.
    bool ModifyOrder(const Order& new_order);

    // Getter method for retrieving trades associated to an order.
    // Returns an empty vector if order could not be found.
    std::vector<Trade> GetTradesFor(uint64_t order_it); 

private:
    // Store a reference to an order in the order book.
    // Used for efficient addressing.
    struct OrderRef {
        std::deque<Order>::iterator it;
        kSide side;
    };

private:
    // Order books: bids.
    std::map<double, OrderQueue, std::greater<double>> bids_;
    // Order books: asks.
    std::map<double, OrderQueue, std::less<double>> asks_;

    // TODO(b/0004): Consider using unordered_map for orders_.

    // Map of order ID to its reference in the order book.
    std::map<uint64_t, OrderRef> orders_;
    // Map of order ID to all the belonging trades.
    std::map<uint64_t, std::vector<Trade>> trades_;
    uint64_t timestamp_;
};

#endif // MATCHING_ENGINE__