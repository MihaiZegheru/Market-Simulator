#ifndef MATCHING_ENGINE__
#define MATCHING_ENGINE__

enum class kSide { BUY, SELL };

struct Order {
    int id;
    kSide side;
    double price;
    int quantity;
};

class MatchingEngine {
public:
    void AddOrder(const Order& order);
    void CancelOrder(int orderId);
    void MatchOrders();
};

#endif // MATCHING_ENGINE__