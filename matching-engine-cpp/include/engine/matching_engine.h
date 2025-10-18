#pragma once

#include <cstdint>
#include <deque>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "engine/order.h"
#include "engine/order_book.h"

namespace engine {

struct TradeExecution {
    std::string tradeId;
    std::string symbol;
    double price;
    std::int64_t quantity;
    OrderSide aggressorSide;
    std::string makerOrderId;
    std::string takerOrderId;
    std::uint64_t sequence;
};

class MatchingEngine {
public:
    using TradeHandler = std::function<void(const TradeExecution&)>;
    using BboHandler = std::function<void(const std::string& symbol, double bestBid, double bestAsk)>;

    MatchingEngine();

    // Submit returns executions generated (synchronous); will rest remaining for LIMIT; IOC cancels remainder; FOK cancels if cannot fully fill.
    std::vector<TradeExecution> submit(Order order);
    bool cancel(const std::string& orderId);

    std::pair<double, double> getBbo(const std::string& symbol) const;
    std::vector<std::pair<double, std::int64_t>> getTopBids(const std::string& symbol, std::size_t depth) const;
    std::vector<std::pair<double, std::int64_t>> getTopAsks(const std::string& symbol, std::size_t depth) const;

    void onTrade(TradeHandler handler);
    void onBbo(BboHandler handler);

private:
    std::unordered_map<std::string, OrderBook> booksBySymbol;
    std::uint64_t nextArrivalSeq{1};
    std::uint64_t nextTradeSeq{1};
    TradeHandler tradeHandler;
    BboHandler bboHandler;

    std::vector<TradeExecution> matchAgainstBook(Order& incoming, OrderBook& book);
    void emitBboIfChanged(const std::string& symbol, const OrderBook& book, std::pair<double, double> oldBbo);
};

} // namespace engine
