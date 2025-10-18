#include <gtest/gtest.h>
#include "engine/order_book.h"
#include "engine/order.h"

class OrderBookTest : public ::testing::Test {
protected:
    OrderBook orderBook;

    void SetUp() override {
        // Initialize the order book for testing
    }

    void TearDown() override {
        // Clean up after each test
    }
};

TEST_F(OrderBookTest, AddOrder) {
    Order order1("1", OrderType::LIMIT, OrderSide::BUY, 100, 50.0);
    orderBook.addOrder(order1);
    EXPECT_EQ(orderBook.getBestBid(), 50.0);
}

TEST_F(OrderBookTest, CancelOrder) {
    Order order1("1", OrderType::LIMIT, OrderSide::BUY, 100, 50.0);
    orderBook.addOrder(order1);
    orderBook.cancelOrder("1");
    EXPECT_EQ(orderBook.getBestBid(), 0.0); // Assuming no other orders exist
}

TEST_F(OrderBookTest, MatchOrders) {
    Order buyOrder("1", OrderType::LIMIT, OrderSide::BUY, 100, 50.0);
    Order sellOrder("2", OrderType::LIMIT, OrderSide::SELL, 100, 50.0);
    orderBook.addOrder(buyOrder);
    orderBook.addOrder(sellOrder);
    EXPECT_EQ(orderBook.getBestBid(), 50.0);
    EXPECT_EQ(orderBook.getBestAsk(), 50.0);
    orderBook.matchOrders();
    EXPECT_EQ(orderBook.getBestBid(), 0.0); // Assuming orders are matched
    EXPECT_EQ(orderBook.getBestAsk(), 0.0); // Assuming orders are matched
}