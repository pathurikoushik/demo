#include "engine/order_book.h"
#include <deque>

using namespace engine;

bool OrderBook::add(const Order& order) {
    if (ordersById.find(order.id) != ordersById.end()) {
        return false;
    }
    auto& levels = (order.side == OrderSide::BUY) ? bids : asks;
    PriceLevel& level = levels[order.price];
    level.orderIds.push_back(order.id);
    level.totalQuantity += order.remaining;
    ordersById.emplace(order.id, order);
    return true;
}

bool OrderBook::cancel(const std::string& orderId) {
    auto it = ordersById.find(orderId);
    if (it == ordersById.end()) {
        return false;
    }
    const Order& ord = it->second;
    bool removed = false;
    if (ord.side == OrderSide::BUY) {
        removed = removeFromLevel(bids, ord.price, ord.id);
    } else {
        removed = removeFromLevel(asks, ord.price, ord.id);
    }
    ordersById.erase(it);
    return removed;
}

std::pair<double, double> OrderBook::getBbo() const {
    double bestBid = bids.empty() ? 0.0 : bids.begin()->first;
    double bestAsk = asks.empty() ? 0.0 : asks.begin()->first;
    return {bestBid, bestAsk};
}

std::vector<std::pair<double, std::int64_t>> OrderBook::topBids(std::size_t depth) const {
    std::vector<std::pair<double, std::int64_t>> result;
    result.reserve(depth);
    std::size_t count = 0;
    for (const auto& kv : bids) {
        result.emplace_back(kv.first, kv.second.totalQuantity);
        if (++count >= depth) break;
    }
    return result;
}

std::vector<std::pair<double, std::int64_t>> OrderBook::topAsks(std::size_t depth) const {
    std::vector<std::pair<double, std::int64_t>> result;
    result.reserve(depth);
    std::size_t count = 0;
    for (const auto& kv : asks) {
        result.emplace_back(kv.first, kv.second.totalQuantity);
        if (++count >= depth) break;
    }
    return result;
}

bool OrderBook::removeFromLevel(std::map<double, PriceLevel, std::greater<double>>& levels, double price, const std::string& orderId) {
    auto it = levels.find(price);
    if (it == levels.end()) return false;
    PriceLevel& level = it->second;
    for (auto qit = level.orderIds.begin(); qit != level.orderIds.end(); ++qit) {
        if (*qit == orderId) {
            auto ordIt = ordersById.find(orderId);
            if (ordIt != ordersById.end()) {
                level.totalQuantity -= ordIt->second.remaining;
            }
            level.orderIds.erase(qit);
            if (level.orderIds.empty()) {
                levels.erase(it);
            }
            return true;
        }
    }
    return false;
}

bool OrderBook::removeFromLevel(std::map<double, PriceLevel, std::less<double>>& levels, double price, const std::string& orderId) {
    auto it = levels.find(price);
    if (it == levels.end()) return false;
    PriceLevel& level = it->second;
    for (auto qit = level.orderIds.begin(); qit != level.orderIds.end(); ++qit) {
        if (*qit == orderId) {
            auto ordIt = ordersById.find(orderId);
            if (ordIt != ordersById.end()) {
                level.totalQuantity -= ordIt->second.remaining;
            }
            level.orderIds.erase(qit);
            if (level.orderIds.empty()) {
                levels.erase(it);
            }
            return true;
        }
    }
    return false;
}

bool OrderBook::applyFill(const std::string& orderId, std::int64_t qty, bool& removed) {
    auto it = ordersById.find(orderId);
    if (it == ordersById.end()) return false;
    Order& ord = it->second;
    if (qty <= 0) return true;
    const std::int64_t applied = std::min(qty, ord.remaining);
    ord.remaining -= applied;
    auto& levels = (ord.side == OrderSide::BUY) ? bids : asks;
    auto lit = levels.find(ord.price);
    if (lit != levels.end()) {
        lit->second.totalQuantity -= applied;
        if (lit->second.totalQuantity <= 0) {
            levels.erase(lit);
        }
    }
    removed = (ord.remaining == 0);
    if (removed) {
        // remove id from level FIFO and erase order
        if (ord.side == OrderSide::BUY) {
            removeFromLevel(bids, ord.price, ord.id);
        } else {
            removeFromLevel(asks, ord.price, ord.id);
        }
        ordersById.erase(it);
    }
    return true;
}
