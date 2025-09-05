#include "matching_engine.h"

#include <algorithm>

#include "tools/log/log.h"

// It will create an entry in trades_, but does not guarantee it will ever be
// populated. It is created here for branch efficieny.
uint64_t MatchingEngine::AddOrder(const Order& new_order) {
    std::lock_guard<std::mutex> lock(engine_mutex_);

    Order order = new_order;
    uint64_t order_id = GenerateOrderID();
    LOG_DEBUG("Add order: " + std::to_string(order_id) +
              " Price: " + std::to_string(order.price) +
              " Qty: " + std::to_string(order.quantity) +
              " Side: " + (order.side == kSideBuy ? "Buy" : "Sell"));

    trades_.insert({order_id, {}});
    auto& trades = trades_[order_id];
    order.id = order_id;

    if (order.side == kSideBuy) {
        while (!asks_.empty() &&
               asks_.begin()->first <= order.price &&
               order.quantity) {

            auto& queue = asks_.begin()->second;
            auto& resting = queue.front();
            
            uint32_t traded_qty = std::min(order.quantity, resting.quantity);
            trades.push_back(Trade{
                .buy_order_id=order.id,
                .sell_order_id=resting.id,
                .price=resting.price,
                .quantity=traded_qty});
            trades_[resting.id].push_back(Trade{
                .buy_order_id=order.id,
                .sell_order_id=resting.id,
                .price=resting.price,
                .quantity=traded_qty});

            resting.quantity -= traded_qty;
            order.quantity -= traded_qty;

            // TODO(b/0002): Add trade logging for all matches.

            if (resting.quantity == 0) {
                queue.pop_front();
                if (queue.empty()) {
                    asks_.erase(asks_.begin());
                }
            }
        }
        if (order.quantity > 0) {
            if (!bids_.contains(order.price)) {
                bids_.insert({order.price, {}});
            }
            auto& queue = bids_[order.price];
            queue.push_back(order);
            orders_.insert({order.id, OrderRef{.it=--queue.end(),
                                               .side=kSideBuy}});
        }
    } else {
        while (!bids_.empty() &&
               bids_.begin()->first >= order.price &&
               order.quantity) {

            auto& queue = bids_.begin()->second;
            auto& resting = queue.front();
            
            uint32_t traded_qty = std::min(order.quantity, resting.quantity);
            trades.push_back(Trade{
                .buy_order_id=resting.id,
                .sell_order_id=order.id,
                .price=resting.price,
                .quantity=traded_qty});
            trades_[resting.id].push_back(Trade{
                .buy_order_id=resting.id,
                .sell_order_id=order.id,
                .price=resting.price,
                .quantity=traded_qty});

            resting.quantity -= traded_qty;
            order.quantity -= traded_qty;

            if (resting.quantity == 0) {
                queue.pop_front();
                if (queue.empty()) {
                    bids_.erase(bids_.begin());
                }
            }
        }
        if (order.quantity > 0) {
            if (!asks_.contains(order.price)) {
                asks_.insert({order.price, {}});
            }
            auto& queue = asks_[order.price];
            queue.push_back(order);
            orders_.insert({order.id, OrderRef{.it=--queue.end(),
                                               .side=kSideSell}});
        }
    }
    flag_book_updated_ = true;
    return order_id;
}

// For memory efficiency it will erase entry from trades_ if no trades have been
// made.
bool MatchingEngine::CancelOrder(uint64_t order_id) {
    std::lock_guard<std::mutex> lock(engine_mutex_);

    auto it = orders_.find(order_id);
    if (it == orders_.end()) {
        return false;
    }
    orders_.erase(it);

    auto ref = it->second;
    double price = ref.it->price;
    if (ref.side == kSideBuy) {
        auto& queue = bids_[price];
        queue.erase(ref.it);
        if (queue.empty()) {
            bids_.erase(price);
        }
    } else {
        auto& queue = asks_[price];
        queue.erase(ref.it);
        if (queue.empty()) {
            asks_.erase(price);
        }
    }

    auto it2 = trades_.find(order_id);
    if (it2 != trades_.end() && it2->second.empty()) {
        trades_.erase(it2);
    }
    flag_book_updated_ = true;
    return true;
}

// price change | quantity increase -> send to back
// quantity decrease -> keep position
uint64_t MatchingEngine::ModifyOrder(const Order& new_order) {
    std::unique_lock<std::mutex> lock(engine_mutex_);

    uint64_t order_id = 0;
    auto it = orders_.find(new_order.id);
    if (it == orders_.end()) {
        return 0;
    }

    auto& ref = it->second;
    auto order = ref.it;
    if (order->price != new_order.price ||
        order->quantity < new_order.quantity) {
        
        // TODO(b/0005): Consider removing some check in this execution flow
        // since already looked-up.

        lock.unlock();
        if (!CancelOrder(new_order.id)) {
            return 0;
        }
        order_id = AddOrder(new_order);
        return order_id;
    }
    order->quantity = new_order.quantity;
    flag_book_updated_ = true;
    return order_id;
}

std::vector<Trade> MatchingEngine::GetTradesFor(uint64_t order_id) {
    auto it = trades_.find(order_id);
    if (it == trades_.end()) {
        return {};
    }
    return it->second;
}
