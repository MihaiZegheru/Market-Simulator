#include "matching_engine.h"

#include <algorithm>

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
            bids_[order.price].push_back(order);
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
            asks_[order.price].push_back(order);
        }
    }
    return trades;
}