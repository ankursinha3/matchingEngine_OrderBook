// Replay benchmark for orderBook.cpp
// Build (Release): g++ -std=c++20 -O2 -DNDEBUG bench.cpp -o bench
// Benchmark harness written with help from Claude (Anthropic).
#define ORDERBOOK_NO_MAIN
#include "orderBook.cpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>
#include <vector>

int main() {
    using Clock = std::chrono::steady_clock;
    constexpr int N = 1'000'000;
    constexpr int WARMUP = 10'000;
    std::mt19937 rng(42);  // fixed seed: same replay every run

    struct Op { bool cancel; OrderId id; Side side; Price price; Quantity qty; };

    // 1. Pre-generate every operation before timing starts.
    std::vector<Op> ops;
    ops.reserve(N + WARMUP);
    std::vector<OrderId> live;
    OrderId next = 1;
    for (int i = 0; i < N + WARMUP; ++i) {
        int r = rng() % 100;
        if (r < 30 && !live.empty()) {  // ~30% cancels of a random live order
            std::size_t j = rng() % live.size();
            ops.push_back({true, live[j], Side::Buy, 0, 0});
            live[j] = live.back();
            live.pop_back();
        } else {
            Side s = (rng() % 2) ? Side::Buy : Side::Sell;
            Price p;
            if (r < 40) {  // ~10% crossing orders
                p = (s == Side::Buy) ? 1010 : 990;
            } else {       // passive orders around a 1000/1001 spread
                p = (s == Side::Buy) ? 1000 - int(rng() % 20) : 1001 + int(rng() % 20);
            }
            OrderId id = next++;
            ops.push_back({false, id, s, p, Quantity(1 + rng() % 100)});
            live.push_back(id);
        }
    }

    Orderbook book;
    auto run = [&](const Op& o) {
        if (o.cancel) book.CancelOrder(o.id);
        else book.AddOrder(std::make_shared<Order>(OrderType::GoodTillCancel, o.id, o.side, o.price, o.qty));
    };

    // 2. Warm up (not recorded).
    for (int i = 0; i < WARMUP; ++i) run(ops[i]);

    // 3. Time each operation.
    std::vector<long long> lat;
    lat.reserve(N);
    auto start = Clock::now();
    for (int i = WARMUP; i < N + WARMUP; ++i) {
        auto a = Clock::now();
        run(ops[i]);
        auto b = Clock::now();
        lat.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(b - a).count());
    }
    double secs = std::chrono::duration<double>(Clock::now() - start).count();

    // 4. Report throughput and percentiles.
    std::sort(lat.begin(), lat.end());
    std::printf("ops:        %d\n", N);
    std::printf("throughput: %.2f M ops/s (includes timer overhead)\n", N / secs / 1e6);
    std::printf("p50:        %lld ns\n", lat[N / 2]);
    std::printf("p99:        %lld ns\n", lat[N * 99 / 100]);
    std::printf("p99.9:      %lld ns\n", lat[N * 999 / 1000]);
    std::printf("resting orders at end: %zu\n", book.Size());
}
