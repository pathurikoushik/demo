#include <gtest/gtest.h>
#include "engine/order.h"

TEST(OrderTest, DefaultConstructor) {
    Order order;
    EXPECT_EQ(order.getType(), OrderType::LIMIT);
    EXPECT_EQ(order.getSide(), OrderSide::BUY);
    EXPECT_EQ(order.getQuantity(), 0);
    EXPECT_EQ(order.getPrice(), 0.0);
}

TEST(OrderTest, ParameterizedConstructor) {
    Order order(OrderType::MARKET, OrderSide::SELL, 100, 50.0);
    EXPECT_EQ(order.getType(), OrderType::MARKET);
    EXPECT_EQ(order.getSide(), OrderSide::SELL);
    EXPECT_EQ(order.getQuantity(), 100);
    EXPECT_EQ(order.getPrice(), 50.0);
}

TEST(OrderTest, SettersAndGetters) {
    Order order;
    order.setType(OrderType::LIMIT);
    order.setSide(OrderSide::BUY);
    order.setQuantity(200);
    order.setPrice(25.0);

    EXPECT_EQ(order.getType(), OrderType::LIMIT);
    EXPECT_EQ(order.getSide(), OrderSide::BUY);
    EXPECT_EQ(order.getQuantity(), 200);
    EXPECT_EQ(order.getPrice(), 25.0);
}