#include "matching_engine.h"

#include <algorithm>

// It will create an entry in trades_, but does not guarantee it will ever be
// populated. It is created here for branch efficieny.
void MatchingEngine::AddOrder(const Order& new_order) {
    Order order = new_order;

    if (!trades_.contains(new_order.id)) {
        trades_.insert({new_order.id, {}});
    }
    auto& trades = trades_[new_order.id];

    if (order.side == kSide::BUY) {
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
                                               .side=kSide::BUY}});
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
                                               .side=kSide::SELL}});
        }
    }
}

// For memory efficiency it will erase entry from trades_ if no trades have been
// made.
bool MatchingEngine::CancelOrder(uint64_t order_id) {
    auto it = orders_.find(order_id);
    if (it == orders_.end()) {
        return false;
    }

    auto ref = it->second;
    double price = ref.it->price;
    if (ref.side == kSide::BUY) {
        auto& queue = bids_[price];
        queue.erase(ref.it);
        if (queue.empty()) {
            bids_.erase(price);
        }
    } else if (ref.side == kSide::SELL) {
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
    return true;
}

// price change | quantity increase -> send to back
// quantity decrease -> keep position
bool MatchingEngine::ModifyOrder(const Order& new_order) {
    auto it = orders_.find(new_order.id);
    if (it == orders_.end()) {
        return false;
    }

    auto& ref = it->second;
    auto order = ref.it;
    if (order->price != new_order.price ||
        order->quantity < new_order.quantity) {
        
        // TODO(b/0005): Consider removing some check in this execution flow
        // since already looked-up.

        if (!CancelOrder(new_order.id)) {
            return false;
        }
        AddOrder(new_order);
    }
    order->quantity = new_order.quantity;
    return true;
}

std::vector<Trade> MatchingEngine::GetTradesFor(uint64_t order_id) {
    auto it = trades_.find(order_id);
    if (it == trades_.end()) {
        return {};
    }
    return it->second;
}
