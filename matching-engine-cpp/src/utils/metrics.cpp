#include "utils/metrics.h"
#include <sstream>
#include <iomanip>

Metrics& Metrics::getInstance() {
    static Metrics instance;
    return instance;
}

void Metrics::incrementCounter(const std::string& name) {
    addToCounter(name, 1);
}

void Metrics::addToCounter(const std::string& name, uint64_t value) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = counters.find(name);
    if (it == counters.end()) {
        counters.emplace(name, value);
    } else {
        it->second.fetch_add(value);
    }
}

uint64_t Metrics::getCounter(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = counters.find(name);
    if (it == counters.end()) {
        return 0;
    }
    
    return it->second.load();
}

void Metrics::recordLatency(const std::string& operation, 
                            std::chrono::microseconds duration) {
    std::lock_guard<std::mutex> lock(mutex);
    
    uint64_t micros = duration.count();
    
    auto& stats = latencyStats[operation];
    stats.count++;
    stats.totalMicros += micros;
    stats.minMicros = std::min(stats.minMicros, micros);
    stats.maxMicros = std::max(stats.maxMicros, micros);
}

std::map<std::string, uint64_t> Metrics::getAllCounters() const {
    std::lock_guard<std::mutex> lock(mutex);
    
    std::map<std::string, uint64_t> result;
    for (const auto& [name, counter] : counters) {
        result[name] = counter.load();
    }
    
    return result;
}

std::string Metrics::getMetricsReport() const {
    std::lock_guard<std::mutex> lock(mutex);
    
    std::ostringstream oss;
    oss << "\n===== Metrics Report =====\n\n";
    
    // Counters
    oss << "Counters:\n";
    for (const auto& [name, counter] : counters) {
        oss << "  " << std::left << std::setw(30) << name << ": " 
            << counter.load() << "\n";
    }
    
    // Latency stats
    oss << "\nLatency Statistics:\n";
    for (const auto& [operation, stats] : latencyStats) {
        oss << "  " << operation << ":\n";
        oss << "    Count: " << stats.count << "\n";
        oss << "    Avg:   " << std::fixed << std::setprecision(2) 
            << stats.getAverage() << " μs\n";
        oss << "    Min:   " << stats.minMicros << " μs\n";
        oss << "    Max:   " << stats.maxMicros << " μs\n";
    }
    
    oss << "\n==========================\n";
    
    return oss.str();
}

void Metrics::reset() {
    std::lock_guard<std::mutex> lock(mutex);
    
    counters.clear();
    latencyStats.clear();
}

// LatencyTimer implementation
LatencyTimer::LatencyTimer(const std::string& operation) 
    : operation(operation), startTime(std::chrono::steady_clock::now()) {}

LatencyTimer::~LatencyTimer() {
    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(
        endTime - startTime);
    
    Metrics::getInstance().recordLatency(operation, duration);
}
