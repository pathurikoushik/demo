#include <gtest/gtest.h>
#include "engine/order_book.h"
#include "engine/order.h"
#include <memory>

class OrderBookTest : public ::testing::Test {
protected:
    std::shared_ptr<OrderBook> orderBook;

    void SetUp() override {
        orderBook = std::make_shared<OrderBook>("BTC-USDT");
    }

    void TearDown() override {
        orderBook.reset();
    }
};

TEST_F(OrderBookTest, InitiallyEmpty) {
    auto bbo = orderBook->getBBO();
    EXPECT_FALSE(bbo.first.has_value());
    EXPECT_FALSE(bbo.second.has_value());
}

TEST_F(OrderBookTest, AddBuyLimitOrder) {
    auto order = std::make_shared<Order>("ORD1", "BTC-USDT", OrderType::LIMIT, 
                                         OrderSide::BUY, 50000.0, 1.0);
    
    auto trades = orderBook->addOrder(order);
    
    EXPECT_TRUE(trades.empty());  // No match, order rests on book
    
    auto bbo = orderBook->getBBO();
    EXPECT_TRUE(bbo.first.has_value());
    EXPECT_EQ(bbo.first.value(), 50000.0);
    EXPECT_FALSE(bbo.second.has_value());
}

TEST_F(OrderBookTest, AddSellLimitOrder) {
    auto order = std::make_shared<Order>("ORD1", "BTC-USDT", OrderType::LIMIT, 
                                         OrderSide::SELL, 51000.0, 1.0);
    
    auto trades = orderBook->addOrder(order);
    
    EXPECT_TRUE(trades.empty());
    
    auto bbo = orderBook->getBBO();
    EXPECT_FALSE(bbo.first.has_value());
    EXPECT_TRUE(bbo.second.has_value());
    EXPECT_EQ(bbo.second.value(), 51000.0);
}

TEST_F(OrderBookTest, MatchingLimitOrders) {
    auto buyOrder = std::make_shared<Order>("ORD1", "BTC-USDT", OrderType::LIMIT, 
                                            OrderSide::BUY, 50000.0, 1.0);
    orderBook->addOrder(buyOrder);
    
    auto sellOrder = std::make_shared<Order>("ORD2", "BTC-USDT", OrderType::LIMIT, 
                                             OrderSide::SELL, 50000.0, 1.0);
    auto trades = orderBook->addOrder(sellOrder);
    
    EXPECT_EQ(trades.size(), 1);
    EXPECT_EQ(trades[0].price, 50000.0);
    EXPECT_EQ(trades[0].quantity, 1.0);
    EXPECT_EQ(trades[0].makerOrderId, "ORD1");
    EXPECT_EQ(trades[0].takerOrderId, "ORD2");
}

TEST_F(OrderBookTest, PartialFill) {
    auto buyOrder = std::make_shared<Order>("ORD1", "BTC-USDT", OrderType::LIMIT, 
                                            OrderSide::BUY, 50000.0, 2.0);
    orderBook->addOrder(buyOrder);
    
    auto sellOrder = std::make_shared<Order>("ORD2", "BTC-USDT", OrderType::LIMIT, 
                                             OrderSide::SELL, 50000.0, 1.0);
    auto trades = orderBook->addOrder(sellOrder);
    
    EXPECT_EQ(trades.size(), 1);
    EXPECT_EQ(trades[0].quantity, 1.0);
    
    // Buyer should still have 1.0 remaining
    auto bbo = orderBook->getBBO();
    EXPECT_TRUE(bbo.first.has_value());
    EXPECT_EQ(bbo.first.value(), 50000.0);
}

TEST_F(OrderBookTest, PriceTimePriority) {
    // Add three buy orders at same price
    auto order1 = std::make_shared<Order>("ORD1", "BTC-USDT", OrderType::LIMIT, 
                                          OrderSide::BUY, 50000.0, 1.0);
    auto order2 = std::make_shared<Order>("ORD2", "BTC-USDT", OrderType::LIMIT, 
                                          OrderSide::BUY, 50000.0, 1.0);
    auto order3 = std::make_shared<Order>("ORD3", "BTC-USDT", OrderType::LIMIT, 
                                          OrderSide::BUY, 50000.0, 1.0);
    
    orderBook->addOrder(order1);
    orderBook->addOrder(order2);
    orderBook->addOrder(order3);
    
    // Add matching sell order
    auto sellOrder = std::make_shared<Order>("ORD4", "BTC-USDT", OrderType::LIMIT, 
                                             OrderSide::SELL, 50000.0, 1.0);
    auto trades = orderBook->addOrder(sellOrder);
    
    EXPECT_EQ(trades.size(), 1);
    EXPECT_EQ(trades[0].makerOrderId, "ORD1");  // First order should match (FIFO)
}

TEST_F(OrderBookTest, MarketOrderBuy) {
    // Add sell orders
    auto sellOrder1 = std::make_shared<Order>("ORD1", "BTC-USDT", OrderType::LIMIT, 
                                              OrderSide::SELL, 50000.0, 1.0);
    auto sellOrder2 = std::make_shared<Order>("ORD2", "BTC-USDT", OrderType::LIMIT, 
                                              OrderSide::SELL, 50100.0, 1.0);
    
    orderBook->addOrder(sellOrder1);
    orderBook->addOrder(sellOrder2);
    
    // Market buy should match at best price
    auto marketOrder = std::make_shared<Order>("ORD3", "BTC-USDT", OrderType::MARKET, 
                                               OrderSide::BUY, 0.0, 1.5);
    auto trades = orderBook->addOrder(marketOrder);
    
    EXPECT_EQ(trades.size(), 2);
    EXPECT_EQ(trades[0].price, 50000.0);
    EXPECT_EQ(trades[0].quantity, 1.0);
    EXPECT_EQ(trades[1].price, 50100.0);
    EXPECT_EQ(trades[1].quantity, 0.5);
}

TEST_F(OrderBookTest, IOCOrderPartialFill) {
    auto sellOrder = std::make_shared<Order>("ORD1", "BTC-USDT", OrderType::LIMIT, 
                                             OrderSide::SELL, 50000.0, 1.0);
    orderBook->addOrder(sellOrder);
    
    // IOC order for more than available - should fill what it can
    auto iocOrder = std::make_shared<Order>("ORD2", "BTC-USDT", OrderType::IOC, 
                                            OrderSide::BUY, 50000.0, 2.0);
    auto trades = orderBook->addOrder(iocOrder);
    
    EXPECT_EQ(trades.size(), 1);
    EXPECT_EQ(trades[0].quantity, 1.0);
    
    // IOC shouldn't rest on book
    auto bbo = orderBook->getBBO();
    EXPECT_FALSE(bbo.first.has_value());
}

TEST_F(OrderBookTest, FOKOrderSuccess) {
    auto sellOrder1 = std::make_shared<Order>("ORD1", "BTC-USDT", OrderType::LIMIT, 
                                              OrderSide::SELL, 50000.0, 1.0);
    auto sellOrder2 = std::make_shared<Order>("ORD2", "BTC-USDT", OrderType::LIMIT, 
                                              OrderSide::SELL, 50000.0, 1.0);
    
    orderBook->addOrder(sellOrder1);
    orderBook->addOrder(sellOrder2);
    
    // FOK order can be completely filled
    auto fokOrder = std::make_shared<Order>("ORD3", "BTC-USDT", OrderType::FOK, 
                                            OrderSide::BUY, 50000.0, 2.0);
    auto trades = orderBook->addOrder(fokOrder);
    
    EXPECT_EQ(trades.size(), 2);
    EXPECT_EQ(fokOrder->getStatus(), OrderStatus::FILLED);
}

TEST_F(OrderBookTest, FOKOrderCancel) {
    auto sellOrder = std::make_shared<Order>("ORD1", "BTC-USDT", OrderType::LIMIT, 
                                             OrderSide::SELL, 50000.0, 1.0);
    orderBook->addOrder(sellOrder);
    
    // FOK order cannot be completely filled - should cancel
    auto fokOrder = std::make_shared<Order>("ORD2", "BTC-USDT", OrderType::FOK, 
                                            OrderSide::BUY, 50000.0, 2.0);
    auto trades = orderBook->addOrder(fokOrder);
    
    EXPECT_EQ(trades.size(), 0);
    EXPECT_EQ(fokOrder->getStatus(), OrderStatus::CANCELLED);
    
    // Original sell order should still be there
    auto bbo = orderBook->getBBO();
    EXPECT_TRUE(bbo.second.has_value());
    EXPECT_EQ(bbo.second.value(), 50000.0);
}

TEST_F(OrderBookTest, CancelOrder) {
    auto order = std::make_shared<Order>("ORD1", "BTC-USDT", OrderType::LIMIT, 
                                         OrderSide::BUY, 50000.0, 1.0);
    orderBook->addOrder(order);
    
    auto bbo = orderBook->getBBO();
    EXPECT_TRUE(bbo.first.has_value());
    
    bool cancelled = orderBook->cancelOrder("ORD1");
    EXPECT_TRUE(cancelled);
    
    bbo = orderBook->getBBO();
    EXPECT_FALSE(bbo.first.has_value());
}

TEST_F(OrderBookTest, GetSnapshot) {
    // Add multiple orders
    orderBook->addOrder(std::make_shared<Order>("B1", "BTC-USDT", OrderType::LIMIT, 
                                                 OrderSide::BUY, 49900.0, 1.0));
    orderBook->addOrder(std::make_shared<Order>("B2", "BTC-USDT", OrderType::LIMIT, 
                                                 OrderSide::BUY, 49800.0, 0.5));
    orderBook->addOrder(std::make_shared<Order>("S1", "BTC-USDT", OrderType::LIMIT, 
                                                 OrderSide::SELL, 50100.0, 1.5));
    orderBook->addOrder(std::make_shared<Order>("S2", "BTC-USDT", OrderType::LIMIT, 
                                                 OrderSide::SELL, 50200.0, 2.0));
    
    auto snapshot = orderBook->getSnapshot(10);
    
    EXPECT_EQ(snapshot.symbol, "BTC-USDT");
    EXPECT_EQ(snapshot.bids.size(), 2);
    EXPECT_EQ(snapshot.asks.size(), 2);
    
    // Verify ordering
    EXPECT_EQ(snapshot.bids[0].first, 49900.0);  // Best bid first
    EXPECT_EQ(snapshot.asks[0].first, 50100.0);  // Best ask first
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
