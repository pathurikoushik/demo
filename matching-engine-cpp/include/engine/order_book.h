#pragma once

#include <cstdint>
#include <map>
#include <queue>
#include <string>
#include <unordered_map>
#include <vector>

#include "engine/order.h"

namespace engine {

struct PriceLevel {
    // FIFO queue of indices into orders storage
    std::deque<std::string> orderIds;
    std::int64_t totalQuantity{0};
};

class OrderBook {
public:
    OrderBook() = default;

    // Adds order to the book (does not perform matching). Returns true if added/rested.
    bool add(const Order& order);
    // Cancel by id; returns true if found and removed.
    bool cancel(const std::string& orderId);
    // Apply fill to an existing resting order; updates remaining and level totals.
    // Returns true if order existed; sets removed=true if order fully filled and removed.
    bool applyFill(const std::string& orderId, std::int64_t qty, bool& removed);
    // Get BBO; returns pair<bestBid, bestAsk>; 0 if empty side.
    std::pair<double, double> getBbo() const;

    // Depth snapshot: top N levels each side as vector of {price, qty}
    std::vector<std::pair<double, std::int64_t>> topBids(std::size_t depth) const;
    std::vector<std::pair<double, std::int64_t>> topAsks(std::size_t depth) const;

    // Accessors
    const std::unordered_map<std::string, Order>& getOrders() const { return ordersById; }

private:
    // For bids: highest price first; for asks: lowest price first
    std::map<double, PriceLevel, std::greater<double>> bids; // price -> FIFO ids
    std::map<double, PriceLevel, std::less<double>> asks;    // price -> FIFO ids

    std::unordered_map<std::string, Order> ordersById;

    bool removeFromLevel(std::map<double, PriceLevel, std::greater<double>>& levels, double price, const std::string& orderId);
    bool removeFromLevel(std::map<double, PriceLevel, std::less<double>>& levels, double price, const std::string& orderId);
};

} // namespace engine
