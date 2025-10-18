#ifndef WEBSOCKET_SERVER_H
#define WEBSOCKET_SERVER_H

#include <string>
#include <set>
#include <map>
#include <memory>
#include <thread>
#include <mutex>
#include <atomic>
#include <functional>

class WebSocketServer {
public:
    WebSocketServer(int port);
    ~WebSocketServer();
    
    void start();
    void stop();
    
    // Broadcast message to all connected clients
    void broadcast(const std::string& message);
    
    // Broadcast to specific channel
    void broadcastToChannel(const std::string& channel, const std::string& message);
    
    // Client subscription management
    void subscribeClient(int clientId, const std::string& channel);
    void unsubscribeClient(int clientId, const std::string& channel);
    
private:
    int port;
    std::atomic<bool> running;
    std::thread serverThread;
    mutable std::mutex mutex;
    
    // Channel subscriptions: channel -> set of client IDs
    std::map<std::string, std::set<int>> subscriptions;
    
    void serverLoop();
};

#endif // WEBSOCKET_SERVER_H
