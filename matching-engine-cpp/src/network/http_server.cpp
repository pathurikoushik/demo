#include "network/http_server.h"
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cstring>
#include <sstream>
#include <vector>

HttpServer::HttpServer(int port) : port(port), running(false) {}

HttpServer::~HttpServer() {
    stop();
}

void HttpServer::start() {
    if (running.load()) return;
    
    running.store(true);
    serverThread = std::thread(&HttpServer::serverLoop, this);
    
    std::cout << "HTTP server started on port " << port << std::endl;
}

void HttpServer::stop() {
    if (!running.load()) return;
    
    running.store(false);
    
    if (serverThread.joinable()) {
        serverThread.join();
    }
    
    std::cout << "HTTP server stopped" << std::endl;
}

void HttpServer::route(const std::string& method, const std::string& path, HttpHandler handler) {
    routes[method][path] = handler;
}

HttpResponse HttpServer::handleRequest(const HttpRequest& request) {
    auto methodIt = routes.find(request.method);
    if (methodIt == routes.end()) {
        return HttpResponse::error(405, "Method not allowed");
    }
    
    auto pathIt = methodIt->second.find(request.path);
    if (pathIt == methodIt->second.end()) {
        return HttpResponse::error(404, "Not found");
    }
    
    try {
        return pathIt->second(request);
    } catch (const std::exception& e) {
        return HttpResponse::error(500, std::string("Internal server error: ") + e.what());
    }
}

void HttpServer::serverLoop() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        std::cerr << "Failed to create HTTP server socket" << std::endl;
        return;
    }
    
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt));
    
    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);
    
    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        std::cerr << "HTTP bind failed on port " << port << std::endl;
        close(server_fd);
        return;
    }
    
    if (listen(server_fd, 10) < 0) {
        std::cerr << "HTTP listen failed" << std::endl;
        close(server_fd);
        return;
    }
    
    while (running.load()) {
        struct sockaddr_in clientAddr;
        socklen_t clientLen = sizeof(clientAddr);
        
        int client_fd = accept(server_fd, (struct sockaddr*)&clientAddr, &clientLen);
        if (client_fd < 0) {
            if (running.load()) {
                std::cerr << "Accept failed" << std::endl;
            }
            continue;
        }
        
        // Read request (simplified - real HTTP parser needed for production)
        char buffer[4096] = {0};
        ssize_t bytesRead = read(client_fd, buffer, sizeof(buffer) - 1);
        
        if (bytesRead > 0) {
            // Parse HTTP request
            std::string requestStr(buffer, bytesRead);
            std::istringstream iss(requestStr);
            
            HttpRequest request;
            std::string firstLine;
            std::getline(iss, firstLine);
            
            std::istringstream lineStream(firstLine);
            std::string path;
            lineStream >> request.method >> path;
            
            // Extract path and query string
            size_t queryPos = path.find('?');
            request.path = (queryPos != std::string::npos) ? path.substr(0, queryPos) : path;
            
            // Find body (after empty line)
            size_t bodyPos = requestStr.find("\r\n\r\n");
            if (bodyPos != std::string::npos) {
                request.body = requestStr.substr(bodyPos + 4);
            }
            
            // Handle request
            HttpResponse response = handleRequest(request);
            
            // Build HTTP response
            std::ostringstream responseStream;
            responseStream << "HTTP/1.1 " << response.statusCode << " OK\r\n";
            
            for (const auto& [key, value] : response.headers) {
                responseStream << key << ": " << value << "\r\n";
            }
            
            responseStream << "Content-Length: " << response.body.length() << "\r\n";
            responseStream << "Access-Control-Allow-Origin: *\r\n";
            responseStream << "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n";
            responseStream << "Access-Control-Allow-Headers: Content-Type\r\n";
            responseStream << "\r\n";
            responseStream << response.body;
            
            std::string responseStr = responseStream.str();
            write(client_fd, responseStr.c_str(), responseStr.length());
        }
        
        close(client_fd);
    }
    
    close(server_fd);
}
