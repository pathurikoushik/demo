#ifndef ORDER_H
#define ORDER_H

#include <string>

enum class OrderType {
    LIMIT,
    MARKET
};

enum class OrderSide {
    BUY,
    SELL
};

class Order {
public:
    Order(int id, OrderType type, OrderSide side, double price, int quantity);

    int getId() const;
    OrderType getType() const;
    OrderSide getSide() const;
    double getPrice() const;
    int getQuantity() const;

private:
    int id;
    OrderType type;
    OrderSide side;
    double price;
    int quantity;
};

#endif // ORDER_H