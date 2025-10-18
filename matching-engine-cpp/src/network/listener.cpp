#include "listener.h"
#include "connection.h"
#include <iostream>
#include <memory>

Listener::Listener(int port) : port(port) {
    // Initialization code for the listener
}

void Listener::start() {
    // Code to start listening for incoming connections
    std::cout << "Listener started on port " << port << std::endl;
}

void Listener::acceptConnection() {
    // Code to accept a new connection and create a Connection object
    std::shared_ptr<Connection> connection = std::make_shared<Connection>();
    // Process the connection
}

void Listener::processOrderSubmission(const Order& order) {
    // Code to process incoming order submission requests
}