#ifndef ORDER_BOOK_H
#define ORDER_BOOK_H

#include "engine/order.h"
#include <map>
#include <vector>
#include <memory>
#include <string>
#include <optional>
#include <functional>

// Trade execution record
struct Trade {
    std::string tradeId;
    std::string symbol;
    double price;
    double quantity;
    std::string makerOrderId;
    std::string takerOrderId;
    std::string aggressorSide;
    std::chrono::system_clock::time_point timestamp;
    
    std::string toJson() const;
};

// Order book snapshot
struct OrderBookSnapshot {
    std::string symbol;
    std::vector<std::pair<double, double>> bids;  // price, quantity
    std::vector<std::pair<double, double>> asks;  // price, quantity
    std::chrono::system_clock::time_point timestamp;
    
    std::string toJson() const;
};

class OrderBook {
public:
    OrderBook(const std::string& symbol);
    ~OrderBook();

    // Order operations
    std::vector<Trade> addOrder(const std::shared_ptr<Order>& order);
    bool cancelOrder(const std::string& orderId);
    
    // BBO queries
    std::optional<double> getBestBid() const;
    std::optional<double> getBestAsk() const;
    std::pair<std::optional<double>, std::optional<double>> getBBO() const;
    
    // Order book snapshot
    OrderBookSnapshot getSnapshot(int depth = 10) const;
    
    // Statistics
    size_t getBidCount() const;
    size_t getAskCount() const;

private:
    std::string symbol;
    
    // Price level -> list of orders (FIFO queue for price-time priority)
    std::map<double, std::vector<std::shared_ptr<Order>>, std::greater<double>> bids; // Descending for bids
    std::map<double, std::vector<std::shared_ptr<Order>>> asks; // Ascending for asks
    
    // Order ID -> Order for quick lookup
    std::map<std::string, std::shared_ptr<Order>> orderMap;
    
    // Matching logic
    std::vector<Trade> matchOrder(const std::shared_ptr<Order>& order);
    std::vector<Trade> matchMarketOrder(const std::shared_ptr<Order>& order);
    std::vector<Trade> matchLimitOrder(const std::shared_ptr<Order>& order);
    std::vector<Trade> matchIOCOrder(const std::shared_ptr<Order>& order);
    std::vector<Trade> matchFOKOrder(const std::shared_ptr<Order>& order);
    
    // Helper methods
    Trade createTrade(const std::shared_ptr<Order>& makerOrder, 
                      const std::shared_ptr<Order>& takerOrder,
                      double price, double quantity);
    void removeFilledOrders();
    bool canFillFOK(const std::shared_ptr<Order>& order);
    
    // Trade ID generation
    static std::string generateTradeId();
};

#endif // ORDER_BOOK_H