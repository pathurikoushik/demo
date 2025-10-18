#include "engine/matching_engine.h"
#include <stdexcept>
#include <algorithm>

MatchingEngine::MatchingEngine() {}

MatchingEngine::~MatchingEngine() {}

std::vector<Trade> MatchingEngine::submitOrder(const std::string& orderId, const std::string& symbol,
                                               const std::string& orderType, const std::string& side,
                                               double price, double quantity) {
    std::lock_guard<std::mutex> lock(mutex);
    
    // Validate inputs
    if (orderId.empty() || symbol.empty()) {
        throw std::invalid_argument("Order ID and symbol cannot be empty");
    }
    
    if (quantity <= 0) {
        throw std::invalid_argument("Quantity must be positive");
    }
    
    OrderType type = parseOrderType(orderType);
    OrderSide orderSide = parseOrderSide(side);
    
    // For market orders, price is not required
    if (type != OrderType::MARKET && price <= 0) {
        throw std::invalid_argument("Price must be positive for limit orders");
    }
    
    // Get or create order book for symbol
    auto orderBook = getOrCreateOrderBook(symbol);
    
    // Create order
    auto order = std::make_shared<Order>(orderId, symbol, type, orderSide, price, quantity);
    
    // Add order and get trades
    std::vector<Trade> trades = orderBook->addOrder(order);
    
    // Notify callbacks
    for (const auto& trade : trades) {
        if (tradeCallback) {
            tradeCallback(trade);
        }
    }
    
    if (marketDataCallback) {
        marketDataCallback(orderBook->getSnapshot(10));
    }
    
    return trades;
}

bool MatchingEngine::cancelOrder(const std::string& symbol, const std::string& orderId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = orderBooks.find(symbol);
    if (it == orderBooks.end()) {
        return false;
    }
    
    bool result = it->second->cancelOrder(orderId);
    
    if (result && marketDataCallback) {
        marketDataCallback(it->second->getSnapshot(10));
    }
    
    return result;
}

OrderBookSnapshot MatchingEngine::getOrderBookSnapshot(const std::string& symbol, int depth) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = orderBooks.find(symbol);
    if (it == orderBooks.end()) {
        // Return empty snapshot
        OrderBookSnapshot snapshot;
        snapshot.symbol = symbol;
        snapshot.timestamp = std::chrono::system_clock::now();
        return snapshot;
    }
    
    return it->second->getSnapshot(depth);
}

std::pair<std::optional<double>, std::optional<double>> MatchingEngine::getBBO(const std::string& symbol) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = orderBooks.find(symbol);
    if (it == orderBooks.end()) {
        return {std::nullopt, std::nullopt};
    }
    
    return it->second->getBBO();
}

void MatchingEngine::setTradeCallback(TradeCallback callback) {
    std::lock_guard<std::mutex> lock(mutex);
    tradeCallback = callback;
}

void MatchingEngine::setMarketDataCallback(MarketDataCallback callback) {
    std::lock_guard<std::mutex> lock(mutex);
    marketDataCallback = callback;
}

std::vector<std::string> MatchingEngine::getSymbols() const {
    std::lock_guard<std::mutex> lock(mutex);
    
    std::vector<std::string> symbols;
    for (const auto& [symbol, _] : orderBooks) {
        symbols.push_back(symbol);
    }
    
    return symbols;
}

std::shared_ptr<OrderBook> MatchingEngine::getOrCreateOrderBook(const std::string& symbol) {
    auto it = orderBooks.find(symbol);
    if (it != orderBooks.end()) {
        return it->second;
    }
    
    auto orderBook = std::make_shared<OrderBook>(symbol);
    orderBooks[symbol] = orderBook;
    return orderBook;
}

OrderType MatchingEngine::parseOrderType(const std::string& typeStr) {
    std::string lower = typeStr;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    
    if (lower == "limit") return OrderType::LIMIT;
    if (lower == "market") return OrderType::MARKET;
    if (lower == "ioc") return OrderType::IOC;
    if (lower == "fok") return OrderType::FOK;
    
    throw std::invalid_argument("Invalid order type: " + typeStr);
}

OrderSide MatchingEngine::parseOrderSide(const std::string& sideStr) {
    std::string lower = sideStr;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    
    if (lower == "buy") return OrderSide::BUY;
    if (lower == "sell") return OrderSide::SELL;
    
    throw std::invalid_argument("Invalid order side: " + sideStr);
}
