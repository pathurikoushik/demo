#include "engine/order_book.h"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <random>
#include <ctime>

// Trade implementation
std::string Trade::toJson() const {
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        timestamp.time_since_epoch()).count();
    
    std::time_t time = std::chrono::system_clock::to_time_t(timestamp);
    std::tm tm = *std::gmtime(&time);
    
    std::ostringstream oss;
    oss << "{"
        << "\"timestamp\":\"" << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S") 
        << "." << std::setfill('0') << std::setw(3) << (ms % 1000) << "Z\","
        << "\"symbol\":\"" << symbol << "\","
        << "\"trade_id\":\"" << tradeId << "\","
        << "\"price\":\"" << std::fixed << std::setprecision(8) << price << "\","
        << "\"quantity\":\"" << std::fixed << std::setprecision(8) << quantity << "\","
        << "\"aggressor_side\":\"" << aggressorSide << "\","
        << "\"maker_order_id\":\"" << makerOrderId << "\","
        << "\"taker_order_id\":\"" << takerOrderId << "\""
        << "}";
    
    return oss.str();
}

// OrderBookSnapshot implementation
std::string OrderBookSnapshot::toJson() const {
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        timestamp.time_since_epoch()).count();
    
    std::time_t time = std::chrono::system_clock::to_time_t(timestamp);
    std::tm tm = *std::gmtime(&time);
    
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(8);
    oss << "{"
        << "\"timestamp\":\"" << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S") 
        << "." << std::setfill('0') << std::setw(3) << (ms % 1000) << "Z\","
        << "\"symbol\":\"" << symbol << "\","
        << "\"asks\":[";
    
    for (size_t i = 0; i < asks.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "[\"" << asks[i].first << "\",\"" << asks[i].second << "\"]";
    }
    
    oss << "],\"bids\":[";
    
    for (size_t i = 0; i < bids.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "[\"" << bids[i].first << "\",\"" << bids[i].second << "\"]";
    }
    
    oss << "]}";
    
    return oss.str();
}

// OrderBook implementation
OrderBook::OrderBook(const std::string& symbol) : symbol(symbol) {}

OrderBook::~OrderBook() {}

std::vector<Trade> OrderBook::addOrder(const std::shared_ptr<Order>& order) {
    if (!order) return {};
    
    // Store in order map
    orderMap[order->getId()] = order;
    
    // Match the order based on type
    return matchOrder(order);
}

bool OrderBook::cancelOrder(const std::string& orderId) {
    auto it = orderMap.find(orderId);
    if (it == orderMap.end()) {
        return false;
    }
    
    auto order = it->second;
    
    // Remove from price level
    if (order->isBuy()) {
        auto priceIt = bids.find(order->getPrice());
        if (priceIt != bids.end()) {
            auto& orders = priceIt->second;
            orders.erase(
                std::remove_if(orders.begin(), orders.end(),
                    [&orderId](const auto& o) { return o->getId() == orderId; }),
                orders.end()
            );
            
            if (orders.empty()) {
                bids.erase(priceIt);
            }
        }
    } else {
        auto priceIt = asks.find(order->getPrice());
        if (priceIt != asks.end()) {
            auto& orders = priceIt->second;
            orders.erase(
                std::remove_if(orders.begin(), orders.end(),
                    [&orderId](const auto& o) { return o->getId() == orderId; }),
                orders.end()
            );
            
            if (orders.empty()) {
                asks.erase(priceIt);
            }
        }
    }
    
    // Remove from order map
    orderMap.erase(it);
    order->setStatus(OrderStatus::CANCELLED);
    
    return true;
}

std::optional<double> OrderBook::getBestBid() const {
    if (bids.empty()) return std::nullopt;
    return bids.begin()->first;
}

std::optional<double> OrderBook::getBestAsk() const {
    if (asks.empty()) return std::nullopt;
    return asks.begin()->first;
}

std::pair<std::optional<double>, std::optional<double>> OrderBook::getBBO() const {
    return {getBestBid(), getBestAsk()};
}

OrderBookSnapshot OrderBook::getSnapshot(int depth) const {
    OrderBookSnapshot snapshot;
    snapshot.symbol = symbol;
    snapshot.timestamp = std::chrono::system_clock::now();
    
    // Get bids
    int count = 0;
    for (const auto& [price, orders] : bids) {
        if (count >= depth) break;
        
        double totalQty = 0.0;
        for (const auto& order : orders) {
            totalQty += order->getRemainingQuantity();
        }
        
        if (totalQty > 0) {
            snapshot.bids.push_back({price, totalQty});
            count++;
        }
    }
    
    // Get asks
    count = 0;
    for (const auto& [price, orders] : asks) {
        if (count >= depth) break;
        
        double totalQty = 0.0;
        for (const auto& order : orders) {
            totalQty += order->getRemainingQuantity();
        }
        
        if (totalQty > 0) {
            snapshot.asks.push_back({price, totalQty});
            count++;
        }
    }
    
    return snapshot;
}

size_t OrderBook::getBidCount() const {
    size_t count = 0;
    for (const auto& [price, orders] : bids) {
        count += orders.size();
    }
    return count;
}

size_t OrderBook::getAskCount() const {
    size_t count = 0;
    for (const auto& [price, orders] : asks) {
        count += orders.size();
    }
    return count;
}

std::vector<Trade> OrderBook::matchOrder(const std::shared_ptr<Order>& order) {
    switch (order->getType()) {
        case OrderType::MARKET:
            return matchMarketOrder(order);
        case OrderType::LIMIT:
            return matchLimitOrder(order);
        case OrderType::IOC:
            return matchIOCOrder(order);
        case OrderType::FOK:
            return matchFOKOrder(order);
        default:
            return {};
    }
}

std::vector<Trade> OrderBook::matchMarketOrder(const std::shared_ptr<Order>& order) {
    std::vector<Trade> trades;
    
    if (order->isBuy()) {
        // Buy market order matches against asks
        while (!asks.empty() && order->getRemainingQuantity() > 0) {
            auto it = asks.begin();
            double price = it->first;
            auto& orders = it->second;
            
            while (!orders.empty() && order->getRemainingQuantity() > 0) {
                auto& makerOrder = orders.front();
                
                double tradeQty = std::min(order->getRemainingQuantity(), 
                                          makerOrder->getRemainingQuantity());
                
                Trade trade = createTrade(makerOrder, order, price, tradeQty);
                trades.push_back(trade);
                
                order->setRemainingQuantity(order->getRemainingQuantity() - tradeQty);
                makerOrder->setRemainingQuantity(makerOrder->getRemainingQuantity() - tradeQty);
                
                if (makerOrder->getRemainingQuantity() == 0) {
                    makerOrder->setStatus(OrderStatus::FILLED);
                    orders.erase(orders.begin());
                } else {
                    makerOrder->setStatus(OrderStatus::PARTIALLY_FILLED);
                }
            }
            
            if (orders.empty()) {
                asks.erase(it);
            }
        }
    } else {
        // Sell market order matches against bids
        while (!bids.empty() && order->getRemainingQuantity() > 0) {
            auto it = bids.begin();
            double price = it->first;
            auto& orders = it->second;
            
            while (!orders.empty() && order->getRemainingQuantity() > 0) {
                auto& makerOrder = orders.front();
                
                double tradeQty = std::min(order->getRemainingQuantity(), 
                                          makerOrder->getRemainingQuantity());
                
                Trade trade = createTrade(makerOrder, order, price, tradeQty);
                trades.push_back(trade);
                
                order->setRemainingQuantity(order->getRemainingQuantity() - tradeQty);
                makerOrder->setRemainingQuantity(makerOrder->getRemainingQuantity() - tradeQty);
                
                if (makerOrder->getRemainingQuantity() == 0) {
                    makerOrder->setStatus(OrderStatus::FILLED);
                    orders.erase(orders.begin());
                } else {
                    makerOrder->setStatus(OrderStatus::PARTIALLY_FILLED);
                }
            }
            
            if (orders.empty()) {
                bids.erase(it);
            }
        }
    }
    
    if (order->getRemainingQuantity() == 0) {
        order->setStatus(OrderStatus::FILLED);
    } else {
        order->setStatus(OrderStatus::CANCELLED);
    }
    
    return trades;
}

std::vector<Trade> OrderBook::matchLimitOrder(const std::shared_ptr<Order>& order) {
    std::vector<Trade> trades;
    
    if (order->isBuy()) {
        // Buy limit order matches against asks
        while (!asks.empty() && order->getRemainingQuantity() > 0) {
            auto it = asks.begin();
            double price = it->first;
            
            if (order->getPrice() < price) break;
            
            auto& orders = it->second;
            
            while (!orders.empty() && order->getRemainingQuantity() > 0) {
                auto& makerOrder = orders.front();
                
                double tradeQty = std::min(order->getRemainingQuantity(), 
                                          makerOrder->getRemainingQuantity());
                
                Trade trade = createTrade(makerOrder, order, price, tradeQty);
                trades.push_back(trade);
                
                order->setRemainingQuantity(order->getRemainingQuantity() - tradeQty);
                makerOrder->setRemainingQuantity(makerOrder->getRemainingQuantity() - tradeQty);
                
                if (makerOrder->getRemainingQuantity() == 0) {
                    makerOrder->setStatus(OrderStatus::FILLED);
                    orders.erase(orders.begin());
                } else {
                    makerOrder->setStatus(OrderStatus::PARTIALLY_FILLED);
                }
                
                if (order->getRemainingQuantity() > 0) {
                    order->setStatus(OrderStatus::PARTIALLY_FILLED);
                }
            }
            
            if (orders.empty()) {
                asks.erase(it);
            }
        }
    } else {
        // Sell limit order matches against bids
        while (!bids.empty() && order->getRemainingQuantity() > 0) {
            auto it = bids.begin();
            double price = it->first;
            
            if (order->getPrice() > price) break;
            
            auto& orders = it->second;
            
            while (!orders.empty() && order->getRemainingQuantity() > 0) {
                auto& makerOrder = orders.front();
                
                double tradeQty = std::min(order->getRemainingQuantity(), 
                                          makerOrder->getRemainingQuantity());
                
                Trade trade = createTrade(makerOrder, order, price, tradeQty);
                trades.push_back(trade);
                
                order->setRemainingQuantity(order->getRemainingQuantity() - tradeQty);
                makerOrder->setRemainingQuantity(makerOrder->getRemainingQuantity() - tradeQty);
                
                if (makerOrder->getRemainingQuantity() == 0) {
                    makerOrder->setStatus(OrderStatus::FILLED);
                    orders.erase(orders.begin());
                } else {
                    makerOrder->setStatus(OrderStatus::PARTIALLY_FILLED);
                }
                
                if (order->getRemainingQuantity() > 0) {
                    order->setStatus(OrderStatus::PARTIALLY_FILLED);
                }
            }
            
            if (orders.empty()) {
                bids.erase(it);
            }
        }
    }
    
    // If remaining quantity, add to book
    if (order->getRemainingQuantity() > 0) {
        if (order->isBuy()) {
            bids[order->getPrice()].push_back(order);
        } else {
            asks[order->getPrice()].push_back(order);
        }
    } else {
        order->setStatus(OrderStatus::FILLED);
    }
    
    return trades;
}

std::vector<Trade> OrderBook::matchIOCOrder(const std::shared_ptr<Order>& order) {
    std::vector<Trade> trades;
    
    if (order->isBuy()) {
        // Buy IOC matches against asks
        while (!asks.empty() && order->getRemainingQuantity() > 0) {
            auto it = asks.begin();
            double price = it->first;
            
            if (order->getPrice() < price) break;
            
            auto& orders = it->second;
            
            while (!orders.empty() && order->getRemainingQuantity() > 0) {
                auto& makerOrder = orders.front();
                
                double tradeQty = std::min(order->getRemainingQuantity(), 
                                          makerOrder->getRemainingQuantity());
                
                Trade trade = createTrade(makerOrder, order, price, tradeQty);
                trades.push_back(trade);
                
                order->setRemainingQuantity(order->getRemainingQuantity() - tradeQty);
                makerOrder->setRemainingQuantity(makerOrder->getRemainingQuantity() - tradeQty);
                
                if (makerOrder->getRemainingQuantity() == 0) {
                    makerOrder->setStatus(OrderStatus::FILLED);
                    orders.erase(orders.begin());
                } else {
                    makerOrder->setStatus(OrderStatus::PARTIALLY_FILLED);
                }
            }
            
            if (orders.empty()) {
                asks.erase(it);
            }
        }
    } else {
        // Sell IOC matches against bids
        while (!bids.empty() && order->getRemainingQuantity() > 0) {
            auto it = bids.begin();
            double price = it->first;
            
            if (order->getPrice() > price) break;
            
            auto& orders = it->second;
            
            while (!orders.empty() && order->getRemainingQuantity() > 0) {
                auto& makerOrder = orders.front();
                
                double tradeQty = std::min(order->getRemainingQuantity(), 
                                          makerOrder->getRemainingQuantity());
                
                Trade trade = createTrade(makerOrder, order, price, tradeQty);
                trades.push_back(trade);
                
                order->setRemainingQuantity(order->getRemainingQuantity() - tradeQty);
                makerOrder->setRemainingQuantity(makerOrder->getRemainingQuantity() - tradeQty);
                
                if (makerOrder->getRemainingQuantity() == 0) {
                    makerOrder->setStatus(OrderStatus::FILLED);
                    orders.erase(orders.begin());
                } else {
                    makerOrder->setStatus(OrderStatus::PARTIALLY_FILLED);
                }
            }
            
            if (orders.empty()) {
                bids.erase(it);
            }
        }
    }
    
    // IOC: Cancel any remaining
    if (order->getRemainingQuantity() > 0) {
        order->setStatus(trades.empty() ? OrderStatus::CANCELLED : OrderStatus::PARTIALLY_FILLED);
    } else {
        order->setStatus(OrderStatus::FILLED);
    }
    
    return trades;
}

std::vector<Trade> OrderBook::matchFOKOrder(const std::shared_ptr<Order>& order) {
    if (!canFillFOK(order)) {
        order->setStatus(OrderStatus::CANCELLED);
        return {};
    }
    
    std::vector<Trade> trades;
    
    if (order->isBuy()) {
        while (!asks.empty() && order->getRemainingQuantity() > 0) {
            auto it = asks.begin();
            double price = it->first;
            auto& orders = it->second;
            
            while (!orders.empty() && order->getRemainingQuantity() > 0) {
                auto& makerOrder = orders.front();
                
                double tradeQty = std::min(order->getRemainingQuantity(), 
                                          makerOrder->getRemainingQuantity());
                
                Trade trade = createTrade(makerOrder, order, price, tradeQty);
                trades.push_back(trade);
                
                order->setRemainingQuantity(order->getRemainingQuantity() - tradeQty);
                makerOrder->setRemainingQuantity(makerOrder->getRemainingQuantity() - tradeQty);
                
                if (makerOrder->getRemainingQuantity() == 0) {
                    makerOrder->setStatus(OrderStatus::FILLED);
                    orders.erase(orders.begin());
                } else {
                    makerOrder->setStatus(OrderStatus::PARTIALLY_FILLED);
                }
            }
            
            if (orders.empty()) {
                asks.erase(it);
            }
        }
    } else {
        while (!bids.empty() && order->getRemainingQuantity() > 0) {
            auto it = bids.begin();
            double price = it->first;
            auto& orders = it->second;
            
            while (!orders.empty() && order->getRemainingQuantity() > 0) {
                auto& makerOrder = orders.front();
                
                double tradeQty = std::min(order->getRemainingQuantity(), 
                                          makerOrder->getRemainingQuantity());
                
                Trade trade = createTrade(makerOrder, order, price, tradeQty);
                trades.push_back(trade);
                
                order->setRemainingQuantity(order->getRemainingQuantity() - tradeQty);
                makerOrder->setRemainingQuantity(makerOrder->getRemainingQuantity() - tradeQty);
                
                if (makerOrder->getRemainingQuantity() == 0) {
                    makerOrder->setStatus(OrderStatus::FILLED);
                    orders.erase(orders.begin());
                } else {
                    makerOrder->setStatus(OrderStatus::PARTIALLY_FILLED);
                }
            }
            
            if (orders.empty()) {
                bids.erase(it);
            }
        }
    }
    
    order->setStatus(OrderStatus::FILLED);
    return trades;
}

bool OrderBook::canFillFOK(const std::shared_ptr<Order>& order) {
    double availableQty = 0.0;
    
    if (order->isBuy()) {
        for (const auto& [price, orders] : asks) {
            if (order->getPrice() < price) break;
            
            for (const auto& makerOrder : orders) {
                availableQty += makerOrder->getRemainingQuantity();
                if (availableQty >= order->getRemainingQuantity()) {
                    return true;
                }
            }
        }
    } else {
        for (const auto& [price, orders] : bids) {
            if (order->getPrice() > price) break;
            
            for (const auto& makerOrder : orders) {
                availableQty += makerOrder->getRemainingQuantity();
                if (availableQty >= order->getRemainingQuantity()) {
                    return true;
                }
            }
        }
    }
    
    return false;
}

Trade OrderBook::createTrade(const std::shared_ptr<Order>& makerOrder, 
                             const std::shared_ptr<Order>& takerOrder,
                             double price, double quantity) {
    Trade trade;
    trade.tradeId = generateTradeId();
    trade.symbol = symbol;
    trade.price = price;
    trade.quantity = quantity;
    trade.makerOrderId = makerOrder->getId();
    trade.takerOrderId = takerOrder->getId();
    trade.aggressorSide = takerOrder->isBuy() ? "buy" : "sell";
    trade.timestamp = std::chrono::system_clock::now();
    
    return trade;
}

std::string OrderBook::generateTradeId() {
    static std::random_device rd;
    static std::mt19937_64 gen(rd());
    static std::uniform_int_distribution<uint64_t> dis;
    
    auto now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count();
    
    std::ostringstream oss;
    oss << "T" << ms << "-" << std::hex << dis(gen);
    
    return oss.str();
}
