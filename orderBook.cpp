#include <iostream>
#include <map>
#include <set>
#include <list>
#include <cmath>
#include <ctime>
#include <deque>
#include <queue>
#include <stack>
#include <limits>
#include <string>
#include <vector>
#include <numeric>
#include <algorithm>
#include <unordered_map>
#include <memory>
#include <variant>
#include <optional>
#include <tuple>
#include <format>

enum class OrderType{
    GoodTillCancel,
    FillAndKill
};

enum class Side {
    Buy,
    Sell
};

using Price = std::int32_t;  // prices can be negative
using Quantity = std::uint32_t; // quantity cannot be negative so unsigned
using OrderId = std::uint32_t;


struct LevelInfo {
    Price price_;
    Quantity quantity_;
};

using LevelInfos = std::vector<LevelInfo>;

class OrderbookLevelInfos {

private:
    LevelInfos bids_;
    LevelInfos asks_;
public:
    OrderbookLevelInfos(const LevelInfo& bids, const LevelInfos& asks)
        : bids_{bids},
          asks_{asks}

    {}

    const LevelInfos& GetBids() {
        return bids_;
    }
    const LevelInfos& GetAsks() {
        return asks_;
    }
};

class Order {
private:
    OrderType orderType_;
    OrderId orderId_;
    Side side_;
    Price price_;
    Quantity initialQuantity_;
    Quantity remainingQuantity_;

public:
    Order(OrderType orderType, OrderId orderId, Side side, Price price, Quantity quantity)
        :orderType_{orderType},
         orderId_{orderId},
         side_{side},
         price_{price},
         initialQuantity_{quantity},
         remainingQuantity_{quantity}
    {}

    //getters

    OrderId GetOrderId() const {
        return orderId_;
    }
    Side GetSide() const {
        return side_;
    }
    Price GetPrice() const {
        return price_;
    }
    OrderType GetOrderType() const {
        return orderType_;
    }
    Quantity GetInitialQuantity() const {
        return initialQuantity_;
    }

    Quantity GetRemainingQuantity() const {
        return remainingQuantity_;
    }

    Quantity GetFilledQuantity() const {
        return GetInitialQuantity() - GetRemainingQuantity();
    }

    void Fill(Quantity quantity) {
        if (quantity > GetRemainingQuantity()) {
            throw std::logic_error(
                std::format("Order cannot be filled because remaining quantity is less")
                );
        }
        remainingQuantity_ -= quantity;
    }
};

using OrderPointer = std::shared_ptr<Order>;
using OrderPointers = std::vector<OrderPointer>;

class OrderModify {
private:
    OrderId orderId_;
    Side side_;
    Price price_;
    Quantity quantity_;
public:
    OrderModify(OrderId orderId, Side side, Price price, Quantity quantity)
    :orderId_{orderId},
    side_{side},
    price_{price},
    quantity_{quantity}
    {}

    OrderId GetOrderId() const {
        return orderId_;
    }
    Price GetPrice() const {
        return price_;
    }
    Side GetSide() const {
        return side_;
    }
    Quantity GetQuantity() const {
        return quantity_;
    }
};

int main() {



    return 0;
}