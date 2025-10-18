#include "engine/order.h"
#include <utility>

using namespace engine;

Order::Order(std::string id_, std::string symbol_, OrderType type_, OrderSide side_, double price_, std::int64_t quantity_, std::uint64_t arrivalSeq_)
    : id(std::move(id_)),
      symbol(std::move(symbol_)),
      type(type_),
      side(side_),
      price(price_),
      quantity(quantity_),
      remaining(quantity_),
      arrivalSeq(arrivalSeq_) {}
