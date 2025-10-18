#include "engine/order.h"

Order::Order(int id, const std::string& type, const std::string& side, double price, int quantity)
    : id(id), type(type), side(side), price(price), quantity(quantity) {}

int Order::getId() const {
    return id;
}

std::string Order::getType() const {
    return type;
}

std::string Order::getSide() const {
    return side;
}

double Order::getPrice() const {
    return price;
}

int Order::getQuantity() const {
    return quantity;
}

void Order::setQuantity(int newQuantity) {
    quantity = newQuantity;
}