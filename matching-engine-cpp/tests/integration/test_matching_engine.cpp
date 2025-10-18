#include <gtest/gtest.h>
#include "engine/matching_engine.h"
#include "engine/order.h"

class MatchingEngineTest : public ::testing::Test {
protected:
    MatchingEngine* matchingEngine;

    void SetUp() override {
        matchingEngine = new MatchingEngine();
    }

    void TearDown() override {
        delete matchingEngine;
    }
};

TEST_F(MatchingEngineTest, TestOrderMatching) {
    Order buyOrder("1", OrderType::BUY, 100, 10.0);
    Order sellOrder("2", OrderType::SELL, 100, 10.0);

    matchingEngine->addOrder(buyOrder);
    matchingEngine->addOrder(sellOrder);

    EXPECT_EQ(matchingEngine->getOrderBook().getBestBid(), 10.0);
    EXPECT_EQ(matchingEngine->getOrderBook().getBestOffer(), 10.0);
    EXPECT_EQ(matchingEngine->getOrderBook().getTotalMatched(), 100);
}

TEST_F(MatchingEngineTest, TestOrderCancellation) {
    Order buyOrder("1", OrderType::BUY, 100, 10.0);
    matchingEngine->addOrder(buyOrder);
    matchingEngine->cancelOrder("1");

    EXPECT_EQ(matchingEngine->getOrderBook().getTotalOrders(), 0);
}

TEST_F(MatchingEngineTest, TestPartialFill) {
    Order buyOrder("1", OrderType::BUY, 100, 10.0);
    Order sellOrder("2", OrderType::SELL, 50, 10.0);

    matchingEngine->addOrder(buyOrder);
    matchingEngine->addOrder(sellOrder);

    EXPECT_EQ(matchingEngine->getOrderBook().getTotalMatched(), 50);
    EXPECT_EQ(matchingEngine->getOrderBook().getTotalOrders(), 1); // Buy order remains
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}