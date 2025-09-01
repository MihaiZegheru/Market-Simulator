#ifndef MATCHING_ENGINE__
#define MATCHING_ENGINE__

#include <deque>
#include <inttypes.h>
#include <map>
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

struct Trade {
    uint64_t buy_order_id;
    uint64_t sell_order_id;
    double price;
    uint32_t quantity;
};

class MatchingEngine {
public:
    MatchingEngine() : timestamp_(0) {};

    // TODO(b/0001): Call AddOrder with a callback to return trades.

    // Returns a list of trades executed as a result of adding the order.
    std::vector<Trade> AddOrder(const Order& order);

    // Cancel an existing order by its ID.
    // Returns true if the order was found and canceled, false otherwise.
    bool CancelOrder(uint64_t order_id);

    // Match orders in the order book.
    // Returns true if any trades were executed, false otherwise.
    bool MatchOrders();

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

    uint64_t timestamp_;
};

#endif // MATCHING_ENGINE__