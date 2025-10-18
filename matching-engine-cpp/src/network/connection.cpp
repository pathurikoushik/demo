#include "connection.h"
#include <iostream>
#include <stdexcept>

Connection::Connection(int socket_fd) : socket_fd(socket_fd), is_connected(true) {}

Connection::~Connection() {
    if (is_connected) {
        close();
    }
}

void Connection::sendMessage(const std::string& message) {
    if (!is_connected) {
        throw std::runtime_error("Connection is closed");
    }
    ssize_t bytes_sent = send(socket_fd, message.c_str(), message.size(), 0);
    if (bytes_sent < 0) {
        throw std::runtime_error("Failed to send message");
    }
}

std::string Connection::receiveMessage() {
    if (!is_connected) {
        throw std::runtime_error("Connection is closed");
    }
    char buffer[1024];
    ssize_t bytes_received = recv(socket_fd, buffer, sizeof(buffer) - 1, 0);
    if (bytes_received < 0) {
        throw std::runtime_error("Failed to receive message");
    }
    buffer[bytes_received] = '\0';
    return std::string(buffer);
}

void Connection::close() {
    if (is_connected) {
        ::close(socket_fd);
        is_connected = false;
    }
}