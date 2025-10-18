#include "order_book.h"
#include "order.h"
#include <map>
#include <vector>
#include <algorithm>
#include <stdexcept>

class OrderBook {
public:
    void addOrder(const Order& order);
    void modifyOrder(const Order& order);
    void cancelOrder(const std::string& orderId);
    std::pair<double, double> getBestBidOffer() const;

private:
    std::map<double, std::vector<Order>> bids; // Price -> Orders
    std::map<double, std::vector<Order>> asks; // Price -> Orders

    void matchOrders();
};

void OrderBook::addOrder(const Order& order) {
    if (order.isBuy()) {
        bids[order.getPrice()].push_back(order);
    } else {
        asks[order.getPrice()].push_back(order);
    }
    matchOrders();
}

void OrderBook::modifyOrder(const Order& order) {
    cancelOrder(order.getId());
    addOrder(order);
}

void OrderBook::cancelOrder(const std::string& orderId) {
    // Implementation for canceling an order by orderId
}

std::pair<double, double> OrderBook::getBestBidOffer() const {
    if (bids.empty() || asks.empty()) {
        throw std::runtime_error("Order book is empty");
    }
    double bestBid = bids.rbegin()->first; // Highest bid
    double bestOffer = asks.begin()->first; // Lowest ask
    return {bestBid, bestOffer};
}

void OrderBook::matchOrders() {
    // Implementation for matching orders based on price-time priority
}