#pragma once
#include <string>
#include <fstream>

class Logger {
public:
    explicit Logger(const std::string& filename);
    Logger(const char* filename);
    ~Logger();

    void log(const std::string& message);

private:
    std::ofstream log_file;
    std::string current_time();
};