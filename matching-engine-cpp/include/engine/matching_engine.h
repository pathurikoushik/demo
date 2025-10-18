#ifndef MATCHING_ENGINE_H
#define MATCHING_ENGINE_H

#include "engine/order.h"
#include "engine/order_book.h"
#include <map>
#include <memory>
#include <mutex>
#include <functional>
#include <vector>

class MatchingEngine {
public:
    MatchingEngine();
    ~MatchingEngine();
    
    // Order operations
    std::vector<Trade> submitOrder(const std::string& orderId, const std::string& symbol,
                                   const std::string& orderType, const std::string& side,
                                   double price, double quantity);
    bool cancelOrder(const std::string& symbol, const std::string& orderId);
    
    // Query operations
    OrderBookSnapshot getOrderBookSnapshot(const std::string& symbol, int depth = 10);
    std::pair<std::optional<double>, std::optional<double>> getBBO(const std::string& symbol);
    
    // Callbacks for trade and market data updates
    using TradeCallback = std::function<void(const Trade&)>;
    using MarketDataCallback = std::function<void(const OrderBookSnapshot&)>;
    
    void setTradeCallback(TradeCallback callback);
    void setMarketDataCallback(MarketDataCallback callback);
    
    // Get supported symbols
    std::vector<std::string> getSymbols() const;

private:
    std::map<std::string, std::shared_ptr<OrderBook>> orderBooks;
    mutable std::mutex mutex;
    
    TradeCallback tradeCallback;
    MarketDataCallback marketDataCallback;
    
    std::shared_ptr<OrderBook> getOrCreateOrderBook(const std::string& symbol);
    OrderType parseOrderType(const std::string& typeStr);
    OrderSide parseOrderSide(const std::string& sideStr);
};

#endif // MATCHING_ENGINE_H