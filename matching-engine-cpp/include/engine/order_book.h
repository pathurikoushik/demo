class OrderBook {
public:
    OrderBook();
    ~OrderBook();

    void addOrder(const Order& order);
    void modifyOrder(const Order& order);
    void cancelOrder(const std::string& orderId);
    std::pair<double, double> getBestBidOffer() const;

private:
    std::map<double, std::vector<Order>> bids; // Price to orders mapping for bids
    std::map<double, std::vector<Order>> asks; // Price to orders mapping for asks

    void matchOrders();
};