#include "logger.h"
#include <iostream>
#include <fstream>
#include <chrono>
#include <sstream>
#include <ctime>
#include <stdexcept>

Logger::Logger(const std::string& filename) : log_file(filename, std::ios::app) {
    if (!log_file.is_open()) {
        throw std::runtime_error("Unable to open log file");
    }
}

Logger::Logger(const char* filename) : Logger(std::string(filename)) {}

Logger::~Logger() {
    if (log_file.is_open()) {
        log_file.close();
    }
}

void Logger::log(const std::string& message) {
    if (log_file.is_open()) {
        log_file << current_time() << " - " << message << std::endl;
    }
}

std::string Logger::current_time() {
    using namespace std::chrono;
    auto now = system_clock::now();
    time_t now_c = system_clock::to_time_t(now);

    std::tm t{};
#if defined(_WIN32) || defined(_WIN64)
    localtime_s(&t, &now_c);
#else
    localtime_r(&now_c, &t);
#endif

    char buf[64];
    if (std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &t) == 0) {
        return std::string();
    }
    return std::string(buf);
}
