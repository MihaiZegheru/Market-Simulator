#include "matching_engine.h"

#include <gtest/gtest.h>

// Test case for AddOrder
struct TradeTestCase {
    Order buy_order;
    Order sell_order;
    std::vector<Trade> expected_trades;
};

std::vector<TradeTestCase> GetTradeTestCases() {
    return {
        TradeTestCase{
            Order{.price = 100., .id = 1, .quantity = 1, .side = kSide::BUY},
            Order{.price = 99., .id = 2, .quantity = 1, .side = kSide::SELL},
            {Trade{.buy_order_id = 1, .sell_order_id = 2, .price = 100., .quantity = 1}}
        },
        TradeTestCase{
            Order{.price = 101., .id = 1, .quantity = 2, .side = kSide::BUY},
            Order{.price = 101., .id = 2, .quantity = 1, .side = kSide::SELL},
            {Trade{.buy_order_id = 1, .sell_order_id = 2, .price = 101., .quantity = 1}}
        },
        TradeTestCase{
            Order{.price = 102., .id = 1, .quantity = 3, .side = kSide::BUY},
            Order{.price = 101., .id = 2, .quantity = 2, .side = kSide::SELL},
            {Trade{.buy_order_id = 1, .sell_order_id = 2, .price = 102., .quantity = 2}}
        }
    };
}

class AddOrderParameterizedTest : public ::testing::TestWithParam<TradeTestCase> {};

TEST_P(AddOrderParameterizedTest, AddOrder) {
    const auto& param = GetParam();
    MatchingEngine engine;

    engine.AddOrder(param.buy_order);
    engine.AddOrder(param.sell_order);

    auto buy_trades = engine.GetTradesFor(param.buy_order.id);
    auto sell_trades = engine.GetTradesFor(param.sell_order.id);

    ASSERT_EQ(buy_trades.size(), param.expected_trades.size());
    ASSERT_EQ(sell_trades.size(), param.expected_trades.size());

    for (size_t i = 0; i < param.expected_trades.size(); ++i) {
        EXPECT_EQ(buy_trades[i], param.expected_trades[i]);
        EXPECT_EQ(sell_trades[i], param.expected_trades[i]);
    }
}

INSTANTIATE_TEST_SUITE_P(
    MatchingEngineTests,
    AddOrderParameterizedTest,
    ::testing::ValuesIn(GetTradeTestCases())
);

// Test case for CancelOrder
struct CancelOrderTestCase {
    std::vector<Order> initial_orders;
    uint64_t cancel_order_id;
    bool expected_result;
};

std::vector<CancelOrderTestCase> GetCancelOrderTestCases() {
    return {
        CancelOrderTestCase{
            {Order{100., 1, 1, kSide::BUY}, Order{101., 2, 1, kSide::SELL}},
            1,
            true
        },
        CancelOrderTestCase{
            {Order{100., 1, 1, kSide::BUY}, Order{101., 2, 1, kSide::SELL}},
            3,
            false
        }
    };
}

class CancelOrderParameterizedTest : public ::testing::TestWithParam<CancelOrderTestCase> {};

TEST_P(CancelOrderParameterizedTest, CancelOrder) {
    const auto& param = GetParam();
    MatchingEngine engine;

    for (const auto& order : param.initial_orders) {
        engine.AddOrder(order);
    }

    bool result = engine.CancelOrder(param.cancel_order_id);
    EXPECT_EQ(result, param.expected_result);

    if (param.expected_result) {
        auto trades = engine.GetTradesFor(param.cancel_order_id);
        EXPECT_TRUE(trades.empty());
    }
}

INSTANTIATE_TEST_SUITE_P(
    CancelOrderTests,
    CancelOrderParameterizedTest,
    ::testing::ValuesIn(GetCancelOrderTestCases())
);

// Test case for ModifyOrder
struct ModifyOrderTestCase {
    std::vector<Order> initial_orders;
    Order modified_order;
    bool expected_result;
    std::vector<Trade> expected_trades;
};

std::vector<ModifyOrderTestCase> GetModifyOrderTestCases() {
    return {
        ModifyOrderTestCase{
            {Order{100., 1, 1, kSide::BUY}, Order{101., 2, 1, kSide::SELL}},
            Order{102., 1, 2, kSide::BUY},
            true,
            {Trade{1, 2, 101., 1}}
        },
        ModifyOrderTestCase{
            {Order{100., 1, 1, kSide::BUY}, Order{102., 2, 1, kSide::SELL}},
            Order{101., 1, 1, kSide::BUY},
            true,
            {}
        },
        ModifyOrderTestCase{
            {Order{100., 1, 1, kSide::BUY}, Order{101., 2, 1, kSide::SELL}},
            Order{103., 3, 2, kSide::BUY},
            false,
            {}
        }
    };
}

class ModifyOrderParameterizedTest : public ::testing::TestWithParam<ModifyOrderTestCase> {};

TEST_P(ModifyOrderParameterizedTest, ModifyOrder) {
    const auto& param = GetParam();
    MatchingEngine engine;

    for (const auto& order : param.initial_orders) {
        engine.AddOrder(order);
    }

    bool result = engine.ModifyOrder(param.modified_order);
    EXPECT_EQ(result, param.expected_result);

    if (param.expected_result) {
        auto trades = engine.GetTradesFor(param.modified_order.id);

        ASSERT_EQ(trades.size(), param.expected_trades.size());
        for (size_t i = 0; i < param.expected_trades.size(); ++i) {
            EXPECT_EQ(trades[i], param.expected_trades[i]);
        }
    }
}

INSTANTIATE_TEST_SUITE_P(
    ModifyOrderTests,
    ModifyOrderParameterizedTest,
    ::testing::ValuesIn(GetModifyOrderTestCases())
);

// Test case for GetTradesFor
struct GetTradesForTestCase {
    std::vector<Order> initial_orders;
    uint64_t order_id;
    std::vector<Trade> expected_trades;
};

std::vector<GetTradesForTestCase> GetGetTradesForTestCases() {
    return {
        GetTradesForTestCase{
            {Order{100., 1, 1, kSide::BUY}, Order{99., 2, 1, kSide::SELL}},
            1,
            {Trade{1, 2, 100., 1}}
        },
        GetTradesForTestCase{
            {Order{100., 1, 1, kSide::BUY}, Order{99., 2, 1, kSide::SELL}},
            2,
            {Trade{1, 2, 100., 1}}
        },
        GetTradesForTestCase{
            {Order{100., 1, 1, kSide::BUY}, Order{99., 2, 1, kSide::SELL}},
            3,
            {}
        }
    };
}

class GetTradesForParameterizedTest : public ::testing::TestWithParam<GetTradesForTestCase> {};

TEST_P(GetTradesForParameterizedTest, GetTradesFor) {
    const auto& param = GetParam();
    MatchingEngine engine;

    for (const auto& order : param.initial_orders) {
        engine.AddOrder(order);
    }

    auto trades = engine.GetTradesFor(param.order_id);
    ASSERT_EQ(trades.size(), param.expected_trades.size());

    for (size_t i = 0; i < param.expected_trades.size(); ++i) {
        EXPECT_EQ(trades[i], param.expected_trades[i]);
    }
}

INSTANTIATE_TEST_SUITE_P(
    GetTradesForTests,
    GetTradesForParameterizedTest,
    ::testing::ValuesIn(GetGetTradesForTestCases())
);
