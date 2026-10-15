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
#include <cstdint>
#include <stdexcept>   // FIX: std::logic_error lives here
#include <functional>  // FIX: std::greater / std::less
#include <iterator>    // FIX: std::prev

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
    OrderbookLevelInfos(const LevelInfos& bids, const LevelInfos& asks)
        : bids_{bids},
          asks_{asks}

    {}

    const LevelInfos& GetBids() const {
        return bids_;
    }
    const LevelInfos& GetAsks() const{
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

    bool isFilled() const {
        return GetRemainingQuantity() == 0;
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
using OrderPointers = std::list<OrderPointer>;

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

    OrderPointer ToOrderPointer(OrderType type) const {
        return std::make_shared<Order>(type, GetOrderId(), GetSide(), GetPrice(), GetQuantity());
    }
};

struct TradeInfo {
    OrderId orderId_;
    Price price_;
    Quantity quantity_;
};

class Trade {
private:

    TradeInfo bidTrade_;
    TradeInfo askTrade_;
public:
    Trade(const TradeInfo& bidTrade, const TradeInfo& askTrade)
        : bidTrade_{bidTrade},
        askTrade_{askTrade}
        {}

    const TradeInfo& GetBidTrade() const {
        return bidTrade_;
    }
    const TradeInfo& GetAskTrade() const {  // FIX: typo GetASkTrade
        return askTrade_;
    }

};


using Trades = std::vector<Trade>;

class Orderbook {
// maps used for bids(descending for best) and asks (ascending for best)
private:

    struct OrderEntry {
        OrderPointer order_{nullptr};
        OrderPointers::iterator location_;
    };

    std::map<Price, OrderPointers, std::greater<Price>>bids_;
    std::map<Price, OrderPointers, std::less<Price>>asks_;
    std::unordered_map<OrderId, OrderEntry> orders_;

    bool canMatch(Side side, Price price) const {  // FIX: const, it doesn't modify the book
        if (side == Side::Buy) {
            if (asks_.empty()) {
                return false;
            }
            const auto& [bestAsk, _] = *asks_.begin();
            return price >= bestAsk;
        } else {
            if (bids_.empty()) {
                return false;
            }
            const auto& [bestBid, _] = *bids_.begin();
            return price <= bestBid;
        }
    }


    // FIX: takes the side of the incoming (aggressive) order, so trades can be
    // priced at the RESTING order's price.
    Trades matchOrders(Side aggressorSide) {
        Trades trades;  // FIX: removed reserve(orders_.size()), it over-allocated

        while (true) {
            if (bids_.empty() || asks_.empty()) {
                break;
            }

            // FIX: keep map iterators so the levels can be erased safely AFTER the inner loop
            auto bidLevel = bids_.begin();
            auto askLevel = asks_.begin();
            auto& [bidPrice, bids] = *bidLevel;
            auto& [askPrice, asks] = *askLevel;

            if (bidPrice < askPrice) {
                break;
            }

            // FIX: both sides of a trade execute at the resting order's price
            const Price tradePrice = (aggressorSide == Side::Buy) ? askPrice : bidPrice;

            while (bids.size() && asks.size()) {
                // FIX: copy the shared_ptrs instead of taking references.
                // pop_front() destroys the list node; a reference would dangle.
                auto bid = bids.front();
                auto ask = asks.front();

                Quantity quantity = std::min(bid->GetRemainingQuantity(), ask->GetRemainingQuantity());

                bid->Fill(quantity);
                ask->Fill(quantity);

                if (bid -> isFilled()) {
                    bids.pop_front();
                    orders_.erase(bid -> GetOrderId());
                }

                if (ask->isFilled()) {
                    asks.pop_front();
                    orders_.erase(ask->GetOrderId());
                }

                trades.push_back(Trade{
                    TradeInfo{bid->GetOrderId(), tradePrice, quantity},
                    TradeInfo{ask->GetOrderId(), tradePrice, quantity}
                });
            }

            // FIX: erase empty levels only after we stop using `bids`/`asks`/`bidPrice`/`askPrice`.
            // Erasing inside the loop destroyed the map node those references point into.
            if (bids.empty()) {
                bids_.erase(bidLevel);
            }
            if (asks.empty()) {
                asks_.erase(askLevel);
            }

            // FIX: removed the FillAndKill block that was here (misnested braces, and it only
            // checked the front order). FAK is now handled once, at the end of AddOrder.
        }
        return trades;
    }
public:
    Trades AddOrder(OrderPointer order) {
        // FIX: reject null and zero-quantity orders (a 0-qty order would sit in the book forever)
        if (!order || order->GetRemainingQuantity() == 0) {
            return { };
        }
        if (orders_.contains(order->GetOrderId())) {
            return { };
        }
        if (order->GetOrderType() == OrderType::FillAndKill && !canMatch(order->GetSide(),order->GetPrice())) {
            return { };
        }

        OrderPointers:: iterator iterator;

        if (order->GetSide() == Side::Buy) {
            auto& orders = bids_[order->GetPrice()];
            orders.push_back(order);
            iterator = std::prev(orders.end());  // FIX: O(1); std::next walked the whole list
        }else {
            auto& orders = asks_[order->GetPrice()];
            orders.push_back(order);
            iterator = std::prev(orders.end());  // FIX: O(1)
        }

        orders_.insert({order->GetOrderId(), OrderEntry{order, iterator}});
        Trades trades = matchOrders(order->GetSide());

        // FIX: a FillAndKill order must never rest. Whatever is left after matching
        // is cancelled here, in one place.
        if (order->GetOrderType() == OrderType::FillAndKill && orders_.contains(order->GetOrderId())) {
            CancelOrder(order->GetOrderId());
        }
        return trades;
    }

    void CancelOrder(OrderId orderId) {
        if (!orders_.contains(orderId)) {
            return;
        }

        auto [order, orderIterator] = orders_.at(orderId);

        orders_.erase(orderId);

        if (order->GetSide() == Side::Sell) {

            auto price = order->GetPrice();
            auto& orders = asks_.at(price);

            orders.erase(orderIterator);

            if (orders.empty()) {
                asks_.erase(price);
            }

        } else {

            auto price = order->GetPrice();
            auto& orders = bids_.at(price);

            orders.erase(orderIterator);

            if (orders.empty()) {
                bids_.erase(price);
            }
        }
    }
    // FIX: renamed from matchOrders(OrderModify), it was overloading the private matcher
    Trades ModifyOrder(OrderModify order){
        if (!orders_.contains(order.GetOrderId()) || order.GetQuantity() == 0) {
            return{ };
        }

        // FIX: copy the type BEFORE CancelOrder erases the entry.
        // The old `const auto& [existingOrder, _]` was a reference into the erased entry.
        const OrderType type = orders_.at(order.GetOrderId()).order_->GetOrderType();
        CancelOrder(order.GetOrderId());
        return AddOrder(order.ToOrderPointer(type));

    }

    std::size_t Size() const {
        return orders_.size();
    }

    OrderbookLevelInfos GetOrderInfos() const {
        LevelInfos bidInfos, askInfos;

        bidInfos.reserve(bids_.size());  // FIX: one entry per price level, not per order
        askInfos.reserve(asks_.size());

        auto CreateLevelInfos = [](Price price, const OrderPointers& orders) {
            return LevelInfo{
                price,
                std::accumulate(orders.begin(),orders.end(),(Quantity)0,
                    [](Quantity runningSum, const OrderPointer& order) {
                        return runningSum + order->GetRemainingQuantity();
                    }
                )
            };
        };
        for (const auto& [price, orders] : bids_) {
            bidInfos.push_back(CreateLevelInfos(price, orders));
        }
        for (const auto& [price,orders] : asks_) {
            askInfos.push_back(CreateLevelInfos(price,orders));
        }

        return OrderbookLevelInfos(bidInfos,askInfos);

    }

};

int main() {
    Orderbook orderbook;
    const OrderId orderId = 1;
    orderbook.AddOrder(std::make_shared<Order>(OrderType::GoodTillCancel,orderId,Side::Buy,100,10));
    std::cout << orderbook.Size() << std::endl;
    orderbook.CancelOrder(orderId);
    std::cout << orderbook.Size() << std::endl;

    // Crossing example: two resting sells, then a buy that sweeps both levels.
    orderbook.AddOrder(std::make_shared<Order>(OrderType::GoodTillCancel, 2, Side::Sell, 101, 5));
    orderbook.AddOrder(std::make_shared<Order>(OrderType::GoodTillCancel, 3, Side::Sell, 102, 5));
    Trades trades = orderbook.AddOrder(std::make_shared<Order>(OrderType::GoodTillCancel, 4, Side::Buy, 102, 7));
    for (const auto& trade : trades) {
        std::cout << "TRADE bid=" << trade.GetBidTrade().orderId_
                  << " ask=" << trade.GetAskTrade().orderId_
                  << " price=" << trade.GetBidTrade().price_
                  << " qty=" << trade.GetBidTrade().quantity_ << std::endl;
    }
    std::cout << orderbook.Size() << std::endl;  // 1: order 3 has 3 left at 102
    return 0;
}