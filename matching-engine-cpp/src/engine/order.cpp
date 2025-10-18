#include "engine/order.h"
#include <sstream>
#include <iomanip>

Order::Order(const std::string& orderId, const std::string& symbol, OrderType type, 
             OrderSide side, double price, double quantity)
    : orderId(orderId), symbol(symbol), type(type), side(side), 
      price(price), quantity(quantity), remainingQuantity(quantity),
      timestamp(std::chrono::system_clock::now()), status(OrderStatus::NEW) {}

std::string Order::getId() const {
    return orderId;
}

std::string Order::getSymbol() const {
    return symbol;
}

OrderType Order::getType() const {
    return type;
}

OrderSide Order::getSide() const {
    return side;
}

double Order::getPrice() const {
    return price;
}

double Order::getQuantity() const {
    return quantity;
}

double Order::getRemainingQuantity() const {
    return remainingQuantity;
}

std::chrono::system_clock::time_point Order::getTimestamp() const {
    return timestamp;
}

OrderStatus Order::getStatus() const {
    return status;
}

void Order::setRemainingQuantity(double qty) {
    remainingQuantity = qty;
}

void Order::setStatus(OrderStatus newStatus) {
    status = newStatus;
}

bool Order::isBuy() const {
    return side == OrderSide::BUY;
}

bool Order::isSell() const {
    return side == OrderSide::SELL;
}

std::string Order::toString() const {
    std::ostringstream oss;
    oss << "Order[id=" << orderId << ", symbol=" << symbol 
        << ", side=" << (isBuy() ? "BUY" : "SELL")
        << ", type=";
    
    switch(type) {
        case OrderType::LIMIT: oss << "LIMIT"; break;
        case OrderType::MARKET: oss << "MARKET"; break;
        case OrderType::IOC: oss << "IOC"; break;
        case OrderType::FOK: oss << "FOK"; break;
    }
    
    oss << ", price=" << std::fixed << std::setprecision(2) << price
        << ", qty=" << quantity
        << ", remaining=" << remainingQuantity << "]";
    
    return oss.str();
}