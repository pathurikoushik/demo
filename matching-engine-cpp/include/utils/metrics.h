class Metrics {
public:
    Metrics();
    void recordOrderProcessed();
    void recordOrderMatched();
    void recordOrderCancelled();
    void reportMetrics() const;

private:
    int ordersProcessed;
    int ordersMatched;
    int ordersCancelled;
};