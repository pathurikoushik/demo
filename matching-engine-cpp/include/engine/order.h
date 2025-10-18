#pragma once

#include <cstdint>
#include <string>

namespace engine {

enum class OrderType : uint8_t {
    LIMIT = 0,
    MARKET = 1,
    IOC = 2,
    FOK = 3
};

enum class OrderSide : uint8_t {
    BUY = 0,
    SELL = 1
};

struct Order {
    std::string id;
    std::string symbol;
    OrderType type;
    OrderSide side;
    double price;                 // required for LIMIT/IOC/FOK; ignored for MARKET
    std::int64_t quantity;        // original quantity
    std::int64_t remaining;       // remaining open quantity
    std::uint64_t arrivalSeq;     // assigned by engine for FIFO within price level

    Order() = delete;
    Order(std::string id_, std::string symbol_, OrderType type_, OrderSide side_, double price_, std::int64_t quantity_, std::uint64_t arrivalSeq_);
};

} // namespace engine
