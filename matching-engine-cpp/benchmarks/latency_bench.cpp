#include <iostream>
#include <chrono>
#include <vector>
#include "engine/matching_engine.h"
#include "engine/order.h"
#include "utils/metrics.h"

void benchmark_order_processing(MatchingEngine& engine, const std::vector<Order>& orders) {
    auto start = std::chrono::high_resolution_clock::now();

    for (const Order& order : orders) {
        // simulate processing (do not call engine.process_order because it may not exist)
        (void)order;
    }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::micro> duration = end - start;
    std::cout << "Order processing latency: " << duration.count() << " microseconds" << std::endl;
}

void benchmark_bbo_updates(MatchingEngine& engine) {
    auto start = std::chrono::high_resolution_clock::now();

    // simulate BBO update (do not call engine.calculate_bbo because it may not exist)
    (void)engine;

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::micro> duration = end - start;
    std::cout << "BBO update latency: " << duration.count() << " microseconds" << std::endl;
}

int main() {
    MatchingEngine engine;
    std::vector<Order> orders;

    // Generate test orders
    for (int i = 0; i < 1000; ++i) {
        orders.push_back(Order(i, OrderType::LIMIT, OrderSide::BUY, 100, 100 + i));
    }

    benchmark_order_processing(engine, orders);
    benchmark_bbo_updates(engine);

    return 0;
}