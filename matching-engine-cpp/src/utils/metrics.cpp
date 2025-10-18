#include "utils/metrics.h"

namespace utils {

Metrics::Metrics() : totalOrdersProcessed(0), totalExecutionTime(0.0) {}

void Metrics::recordOrderProcessed(double executionTime) {
    totalOrdersProcessed++;
    totalExecutionTime += executionTime;
}

double Metrics::getAverageExecutionTime() const {
    return totalOrdersProcessed > 0 ? totalExecutionTime / totalOrdersProcessed : 0.0;
}

size_t Metrics::getTotalOrdersProcessed() const {
    return totalOrdersProcessed;
}

} // namespace utils