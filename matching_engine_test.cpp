#include "matching_engine.h"

#include <gtest/gtest.h>

TEST(MatchingEngineTest, SimpleTrade) {
    MatchingEngine engine;
    Order buyOrder{100., 1, 1, kSide::BUY};
    Order sellOrder{99., 2, 2, kSide::SELL};

    auto buyTrades = engine.AddOrder(buyOrder);
    auto sellTrades = engine.AddOrder(sellOrder);

    ASSERT_EQ(buyTrades.size(), 0);
    ASSERT_EQ(sellTrades.size(), 1);

    EXPECT_EQ(sellTrades[0].buy_order_id, 1);
    EXPECT_EQ(sellTrades[0].sell_order_id, 2);
    EXPECT_DOUBLE_EQ(sellTrades[0].price, 100.);
    EXPECT_EQ(sellTrades[0].quantity, 1);
}

TEST(MatchingEngineTest, CancelOrder) {
    MatchingEngine engine;
    Order buyOrder{100., 1, 1, kSide::BUY};
    engine.AddOrder(buyOrder);

    bool canceled = engine.CancelOrder(1);
    ASSERT_TRUE(canceled);

    Order sellOrder{99., 2, 1, kSide::SELL};
    auto sellTrades = engine.AddOrder(sellOrder);
    ASSERT_EQ(sellTrades.size(), 0);
}
