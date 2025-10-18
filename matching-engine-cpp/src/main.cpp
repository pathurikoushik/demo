#include <iostream>
#include "engine/matching_engine.h"
#include "network/listener.h"

int main() {
    // Initialize the matching engine
    MatchingEngine matchingEngine;

    // Set up the network listener for incoming orders
    Listener listener(matchingEngine);
    listener.start();

    std::cout << "Matching engine is running..." << std::endl;

    // Keep the application running
    while (true) {
        // Here you can add logic to handle application shutdown if needed
    }

    return 0;
}