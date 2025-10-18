#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include <string>
#include <functional>
#include <map>
#include <thread>
#include <atomic>

struct HttpRequest {
    std::string method;
    std::string path;
    std::map<std::string, std::string> headers;
    std::string body;
};

struct HttpResponse {
    int statusCode;
    std::map<std::string, std::string> headers;
    std::string body;
    
    HttpResponse() : statusCode(200) {}
    
    static HttpResponse ok(const std::string& body, const std::string& contentType = "application/json") {
        HttpResponse resp;
        resp.statusCode = 200;
        resp.headers["Content-Type"] = contentType;
        resp.body = body;
        return resp;
    }
    
    static HttpResponse error(int code, const std::string& message) {
        HttpResponse resp;
        resp.statusCode = code;
        resp.headers["Content-Type"] = "application/json";
        resp.body = "{\"error\":\"" + message + "\"}";
        return resp;
    }
};

using HttpHandler = std::function<HttpResponse(const HttpRequest&)>;

class HttpServer {
public:
    HttpServer(int port);
    ~HttpServer();
    
    void start();
    void stop();
    
    // Register route handlers
    void route(const std::string& method, const std::string& path, HttpHandler handler);
    
private:
    int port;
    std::atomic<bool> running;
    std::thread serverThread;
    
    std::map<std::string, std::map<std::string, HttpHandler>> routes; // method -> path -> handler
    
    void serverLoop();
    HttpResponse handleRequest(const HttpRequest& request);
};

#endif // HTTP_SERVER_H
