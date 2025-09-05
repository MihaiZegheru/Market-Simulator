#ifndef MATCHING_ENGINE__
#define MATCHING_ENGINE__

#include <deque>
#include <inttypes.h>
#include <map>
#include <mutex>
#include <ostream>
#include <vector>

#include "market/common/structures.h"

using OrderQueue = std::deque<Order>;

class MatchingEngine {
public:
    MatchingEngine() : timestamp_(0), next_order_id_(1), flag_book_updated_(0) {};

    // TODO(b/0001): Call AddOrder with a callback to return trades.

    // Returns the ID of the generated order.
    uint64_t AddOrder(const Order& new_order);

    // Cancel an existing order by its ID.
    // Returns true if the order was found and canceled, false otherwise.
    bool CancelOrder(uint64_t order_id);

    // Modify an existing order by its ID.
    // Returns the new order_id if the order was found and modified,
    // false otherwise.
    //
    // new_order should have the same ID as the existing order.
    uint64_t ModifyOrder(const Order& new_order);

    // Getter method for retrieving trades associated to an order.
    // Returns an empty vector if order could not be found.
    std::vector<Trade> GetTradesFor(uint64_t order_it);

    inline const std::map<double, OrderQueue, std::greater<double>>& GetBids() const {
        return bids_;
    };

    inline const std::map<double, OrderQueue, std::less<double>>& GetAsks() const {
        return asks_;
    };

public:
    std::mutex engine_mutex_;
    bool flag_book_updated_;

private:
    uint64_t GenerateOrderID() {
        return next_order_id_++;
    }

private:
    // Store a reference to an order in the order book.
    // Used for efficient addressing.
    struct OrderRef {
        std::deque<Order>::iterator it;
        bool side;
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
    
    uint64_t next_order_id_;
    uint64_t timestamp_;
};

#endif // MATCHING_ENGINE__