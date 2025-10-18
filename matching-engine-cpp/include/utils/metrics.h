#ifndef METRICS_H
#define METRICS_H

#include <string>
#include <map>
#include <atomic>
#include <mutex>
#include <chrono>

class Metrics {
public:
    static Metrics& getInstance();
    
    // Counter operations
    void incrementCounter(const std::string& name);
    void addToCounter(const std::string& name, uint64_t value);
    uint64_t getCounter(const std::string& name) const;
    
    // Latency tracking
    void recordLatency(const std::string& operation, 
                      std::chrono::microseconds duration);
    
    // Get statistics
    std::map<std::string, uint64_t> getAllCounters() const;
    std::string getMetricsReport() const;
    
    // Reset
    void reset();
    
private:
    Metrics() = default;
    ~Metrics() = default;
    
    Metrics(const Metrics&) = delete;
    Metrics& operator=(const Metrics&) = delete;
    
    mutable std::mutex mutex;
    std::map<std::string, std::atomic<uint64_t>> counters;
    
    struct LatencyStats {
        uint64_t count = 0;
        uint64_t totalMicros = 0;
        uint64_t minMicros = UINT64_MAX;
        uint64_t maxMicros = 0;
        
        double getAverage() const {
            return count > 0 ? static_cast<double>(totalMicros) / count : 0.0;
        }
    };
    
    std::map<std::string, LatencyStats> latencyStats;
};

// RAII helper for latency measurement
class LatencyTimer {
public:
    LatencyTimer(const std::string& operation);
    ~LatencyTimer();
    
private:
    std::string operation;
    std::chrono::steady_clock::time_point startTime;
};

#endif // METRICS_H
