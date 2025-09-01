#include "matching_engine.h"

#include <gtest/gtest.h>

TEST(MatchingEngineTest, SimpleTrade) {
    MatchingEngine engine;
    Order buyOrder{100., 1, 1, kSide::BUY};
    Order sellOrder{99., 2, 2, kSide::SELL};

    engine.AddOrder(buyOrder);
    auto buyTrades = engine.GetTradesFor(buyOrder.id);

    ASSERT_EQ(buyTrades.size(), 0);
    
    engine.AddOrder(sellOrder);
    auto sellTrades = engine.GetTradesFor(sellOrder.id);
    buyTrades = engine.GetTradesFor(buyOrder.id);

    ASSERT_EQ(sellTrades.size(), 1);
    ASSERT_EQ(buyTrades.size(), 1);

    EXPECT_EQ(sellTrades[0].buy_order_id, 1);
    EXPECT_EQ(sellTrades[0].sell_order_id, 2);
    EXPECT_DOUBLE_EQ(sellTrades[0].price, 100.);
    EXPECT_EQ(sellTrades[0].quantity, 1);
}

TEST(MatchingEngineTest, CancelOrder) {
    MatchingEngine engine;
    Order buyOrder{100., 1, 1, kSide::BUY};
    Order sellOrder{99., 2, 1, kSide::SELL};

    engine.AddOrder(buyOrder);

    bool canceled = engine.CancelOrder(1);

    ASSERT_TRUE(canceled);

    engine.AddOrder(sellOrder);
    auto sellTrades = engine.GetTradesFor(sellOrder.id);

    ASSERT_EQ(sellTrades.size(), 0);
}

TEST(MatchingEngineTest, ModifyOrder) {
    MatchingEngine engine;
    Order buyOrder{100., 1, 1, kSide::BUY};
    Order buyOrder2{101., 1, 2, kSide::BUY};
    Order sellOrder{101., 2, 2, kSide::SELL};
    Trade wantTrade = Trade{.buy_order_id=1,
                            .sell_order_id=2,
                            .price=101.,
                            .quantity=2};

    engine.AddOrder(buyOrder);
    engine.AddOrder(sellOrder);

    auto buyTrades = engine.GetTradesFor(buyOrder.id);
    auto sellTrades = engine.GetTradesFor(sellOrder.id);

    ASSERT_EQ(sellTrades.size(), 0);
    ASSERT_EQ(buyTrades.size(), 0);

    bool moodified = engine.ModifyOrder(buyOrder2);

    ASSERT_TRUE(moodified);

    buyTrades = engine.GetTradesFor(buyOrder.id);
    sellTrades = engine.GetTradesFor(sellOrder.id);

    ASSERT_EQ(sellTrades.size(), 1);
    ASSERT_EQ(buyTrades.size(), 1);
    EXPECT_EQ(buyTrades[0], wantTrade);
}
