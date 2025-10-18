#ifndef MATCHING_ENGINE_H
#define MATCHING_ENGINE_H

#include "order.h"
#include "order_book.h"
#include <vector>
#include <memory>

class MatchingEngine {
public:
    MatchingEngine();
    void addOrder(const Order& order);
    void cancelOrder(const std::string& orderId);
    std::vector<Order> matchOrders();
    OrderBook getOrderBook() const;

private:
    OrderBook orderBook;
    void processOrder(const Order& order);
};

#endif // MATCHING_ENGINE_H