#include "matching_engine.h"

#include <algorithm>

#include <iostream>

std::vector<Trade> MatchingEngine::AddOrder(const Order& new_order) {
    std::vector<Trade> trades;

    Order order = new_order;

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
    return trades;
}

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
    } else {
        auto& queue = asks_[price];
        queue.erase(ref.it);
        if (queue.empty()) {
            asks_.erase(price);
        }
    }
    return true;
}