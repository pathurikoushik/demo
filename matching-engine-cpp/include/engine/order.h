#ifndef ORDER_H
#define ORDER_H

#include <string>
#include <chrono>

enum class OrderType {
    LIMIT,
    MARKET,
    IOC,  // Immediate-Or-Cancel
    FOK   // Fill-Or-Kill
};

enum class OrderSide {
    BUY,
    SELL
};

enum class OrderStatus {
    NEW,
    PARTIALLY_FILLED,
    FILLED,
    CANCELLED
};

class Order {
public:
    Order(const std::string& orderId, const std::string& symbol, OrderType type, 
          OrderSide side, double price, double quantity);

    // Getters
    std::string getId() const;
    std::string getSymbol() const;
    OrderType getType() const;
    OrderSide getSide() const;
    double getPrice() const;
    double getQuantity() const;
    double getRemainingQuantity() const;
    std::chrono::system_clock::time_point getTimestamp() const;
    OrderStatus getStatus() const;

    // Setters
    void setRemainingQuantity(double qty);
    void setStatus(OrderStatus status);
    
    // Utility
    bool isBuy() const;
    bool isSell() const;
    std::string toString() const;

private:
    std::string orderId;
    std::string symbol;
    OrderType type;
    OrderSide side;
    double price;
    double quantity;
    double remainingQuantity;
    std::chrono::system_clock::time_point timestamp;
    OrderStatus status;
};

#endif // ORDER_H