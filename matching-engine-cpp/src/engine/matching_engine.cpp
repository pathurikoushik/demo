#include "matching_engine.h"
#include "order_book.h"
#include "order.h"
#include <iostream>
#include <unordered_map>
#include <queue>
#include <memory>

class MatchingEngine {
public:
    MatchingEngine() = default;

    void addOrder(const Order& order) {
        if (order.side == OrderSide::BUY) {
            buyOrders.push(order);
        } else {
            sellOrders.push(order);
        }
        matchOrders();
    }

    void matchOrders() {
        while (!buyOrders.empty() && !sellOrders.empty()) {
            const Order& buyOrder = buyOrders.top();
            const Order& sellOrder = sellOrders.top();

            if (buyOrder.price >= sellOrder.price) {
                executeOrder(buyOrder, sellOrder);
            } else {
                break;
            }
        }
    }

private:
    void executeOrder(const Order& buyOrder, const Order& sellOrder) {
        std::cout << "Executing order: " << buyOrder.id << " with " << sellOrder.id << std::endl;
        // Logic to handle order execution and updating order book
        // This is a placeholder for actual execution logic
    }

    std::priority_queue<Order, std::vector<Order>, OrderComparator> buyOrders;
    std::priority_queue<Order, std::vector<Order>, OrderComparator> sellOrders;
};