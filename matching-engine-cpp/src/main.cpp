#include <iostream>
#include <signal.h>
#include <atomic>
#include <sstream>
#include "engine/matching_engine.h"
#include "network/http_server.h"
#include "network/websocket_server.h"
#include "utils/logger.h"

std::atomic<bool> running(true);

void signalHandler(int signal) {
    std::cout << "\nShutting down gracefully..." << std::endl;
    running.store(false);
}

// Parse JSON manually (simple implementation - for production use a JSON library)
std::map<std::string, std::string> parseSimpleJson(const std::string& json) {
    std::map<std::string, std::string> result;
    
    size_t pos = 0;
    while (pos < json.length()) {
        size_t keyStart = json.find('"', pos);
        if (keyStart == std::string::npos) break;
        
        size_t keyEnd = json.find('"', keyStart + 1);
        if (keyEnd == std::string::npos) break;
        
        std::string key = json.substr(keyStart + 1, keyEnd - keyStart - 1);
        
        size_t colon = json.find(':', keyEnd);
        if (colon == std::string::npos) break;
        
        size_t valueStart = json.find_first_not_of(" \t\n\r", colon + 1);
        if (valueStart == std::string::npos) break;
        
        std::string value;
        if (json[valueStart] == '"') {
            size_t valueEnd = json.find('"', valueStart + 1);
            if (valueEnd == std::string::npos) break;
            value = json.substr(valueStart + 1, valueEnd - valueStart - 1);
            pos = valueEnd + 1;
        } else {
            size_t valueEnd = json.find_first_of(",}", valueStart);
            if (valueEnd == std::string::npos) break;
            value = json.substr(valueStart, valueEnd - valueStart);
            // Trim whitespace
            value.erase(0, value.find_first_not_of(" \t\n\r"));
            value.erase(value.find_last_not_of(" \t\n\r") + 1);
            pos = valueEnd;
        }
        
        result[key] = value;
    }
    
    return result;
}

int main(int argc, char* argv[]) {
    // Setup signal handlers
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    std::cout << "==================================================" << std::endl;
    std::cout << "  Cryptocurrency Matching Engine v1.0" << std::endl;
    std::cout << "  REG NMS-Inspired Price-Time Priority" << std::endl;
    std::cout << "==================================================" << std::endl;
    std::cout << std::endl;
    
    // Initialize matching engine
    auto matchingEngine = std::make_shared<MatchingEngine>();
    
    // Initialize servers
    HttpServer httpServer(8080);
    WebSocketServer wsMarketData(8081);
    WebSocketServer wsTrades(8082);
    
    // Set up trade callback to broadcast trades
    matchingEngine->setTradeCallback([&wsTrades](const Trade& trade) {
        std::string tradeJson = trade.toJson();
        wsTrades.broadcastToChannel("trades", tradeJson);
        std::cout << "[TRADE] " << tradeJson << std::endl;
    });
    
    // Set up market data callback to broadcast order book updates
    matchingEngine->setMarketDataCallback([&wsMarketData](const OrderBookSnapshot& snapshot) {
        std::string snapshotJson = snapshot.toJson();
        wsMarketData.broadcastToChannel("market_data", snapshotJson);
    });
    
    // ===== HTTP API Routes =====
    
    // POST /api/v1/order - Submit new order
    httpServer.route("POST", "/api/v1/order", [matchingEngine](const HttpRequest& req) -> HttpResponse {
        try {
            auto params = parseSimpleJson(req.body);
            
            std::string orderId = params["order_id"];
            std::string symbol = params["symbol"];
            std::string type = params["type"];
            std::string side = params["side"];
            double price = params.count("price") ? std::stod(params["price"]) : 0.0;
            double quantity = std::stod(params["quantity"]);
            
            auto trades = matchingEngine->submitOrder(orderId, symbol, type, side, price, quantity);
            
            std::ostringstream oss;
            oss << "{\"status\":\"success\",\"order_id\":\"" << orderId 
                << "\",\"message\":\"Order submitted successfully\""
                << ",\"trades\":[";
            
            for (size_t i = 0; i < trades.size(); ++i) {
                if (i > 0) oss << ",";
                oss << trades[i].toJson();
            }
            
            oss << "]}";
            
            return HttpResponse::ok(oss.str());
            
        } catch (const std::exception& e) {
            return HttpResponse::error(400, e.what());
        }
    });
    
    // POST /api/v1/order/cancel - Cancel order
    httpServer.route("POST", "/api/v1/order/cancel", [matchingEngine](const HttpRequest& req) -> HttpResponse {
        try {
            auto params = parseSimpleJson(req.body);
            
            std::string orderId = params["order_id"];
            std::string symbol = params["symbol"];
            
            bool success = matchingEngine->cancelOrder(symbol, orderId);
            
            if (success) {
                return HttpResponse::ok("{\"status\":\"success\",\"message\":\"Order cancelled successfully\"}");
            } else {
                return HttpResponse::error(404, "Order not found");
            }
            
        } catch (const std::exception& e) {
            return HttpResponse::error(400, e.what());
        }
    });
    
    // GET /api/v1/orderbook - Get order book snapshot
    httpServer.route("GET", "/api/v1/orderbook", [matchingEngine](const HttpRequest& req) -> HttpResponse {
        try {
            // Extract symbol from query (simplified - parse query string properly in production)
            std::string symbol = "BTC-USDT"; // Default
            
            // Parse query string from path if needed
            size_t queryPos = req.path.find('?');
            if (queryPos != std::string::npos) {
                std::string query = req.path.substr(queryPos + 1);
                size_t symPos = query.find("symbol=");
                if (symPos != std::string::npos) {
                    size_t endPos = query.find('&', symPos);
                    if (endPos == std::string::npos) endPos = query.length();
                    symbol = query.substr(symPos + 7, endPos - symPos - 7);
                }
            }
            
            auto snapshot = matchingEngine->getOrderBookSnapshot(symbol, 10);
            return HttpResponse::ok(snapshot.toJson());
            
        } catch (const std::exception& e) {
            return HttpResponse::error(400, e.what());
        }
    });
    
    // GET /api/v1/bbo - Get Best Bid and Offer
    httpServer.route("GET", "/api/v1/bbo", [matchingEngine](const HttpRequest& req) -> HttpResponse {
        try {
            std::string symbol = "BTC-USDT"; // Default - parse from query in production
            
            auto [bid, ask] = matchingEngine->getBBO(symbol);
            
            std::ostringstream oss;
            oss << "{\"symbol\":\"" << symbol << "\",\"best_bid\":";
            
            if (bid.has_value()) {
                oss << "\"" << std::fixed << std::setprecision(8) << bid.value() << "\"";
            } else {
                oss << "null";
            }
            
            oss << ",\"best_ask\":";
            
            if (ask.has_value()) {
                oss << "\"" << std::fixed << std::setprecision(8) << ask.value() << "\"";
            } else {
                oss << "null";
            }
            
            oss << "}";
            
            return HttpResponse::ok(oss.str());
            
        } catch (const std::exception& e) {
            return HttpResponse::error(400, e.what());
        }
    });
    
    // GET /health - Health check
    httpServer.route("GET", "/health", [](const HttpRequest& req) -> HttpResponse {
        return HttpResponse::ok("{\"status\":\"healthy\",\"service\":\"matching-engine\"}");
    });
    
    // Start servers
    httpServer.start();
    wsMarketData.start();
    wsTrades.start();
    
    std::cout << "Server Status:" << std::endl;
    std::cout << "  - HTTP API:           http://localhost:8080" << std::endl;
    std::cout << "  - WebSocket (Market): ws://localhost:8081" << std::endl;
    std::cout << "  - WebSocket (Trades): ws://localhost:8082" << std::endl;
    std::cout << std::endl;
    std::cout << "API Endpoints:" << std::endl;
    std::cout << "  - POST   /api/v1/order         - Submit order" << std::endl;
    std::cout << "  - POST   /api/v1/order/cancel  - Cancel order" << std::endl;
    std::cout << "  - GET    /api/v1/orderbook     - Get order book" << std::endl;
    std::cout << "  - GET    /api/v1/bbo           - Get BBO" << std::endl;
    std::cout << "  - GET    /health               - Health check" << std::endl;
    std::cout << std::endl;
    std::cout << "Press Ctrl+C to stop..." << std::endl;
    std::cout << "==================================================" << std::endl;
    
    // Main loop
    while (running.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    // Cleanup
    httpServer.stop();
    wsMarketData.stop();
    wsTrades.stop();
    
    std::cout << "Matching engine stopped." << std::endl;
    
    return 0;
}
