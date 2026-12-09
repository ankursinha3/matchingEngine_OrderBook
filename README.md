# Limit Order Book & Matching Engine (C++20)

A single-threaded limit order book and matching engine written in C++20, with price-time priority matching.

## Features

- **Order types:** Good-Till-Cancel (rests until filled or cancelled) and Fill-and-Kill (matches what it can immediately; any remainder is cancelled).
- **Operations:** add, cancel and modify (modify = cancel + re-add, keeping the original order type).
- **Price-time priority:** bids in a `std::map` sorted highest-first, asks lowest-first; each price level is a `std::list` FIFO queue.
- **O(1) cancel:** an `std::unordered_map` from order ID to the order's list iterator.
- **Trade pricing:** trades execute at the resting order's price.
- **Validation:** duplicate order IDs and zero-quantity orders are rejected.
- **Level snapshot:** `GetOrderInfos()` returns aggregated quantity per price level for both sides.

## Build and run

Requires CMake and a C++20 compiler (`<format>` support needed: GCC 13+, Clang 17+, or recent Apple Clang).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/matchingEngine_OrderBook
```

`main()` runs a small demo: add and cancel an order, then a buy that sweeps two resting sell levels and prints the resulting trades.

## Design notes

| Structure | Purpose | Cost |
|---|---|---|
| `std::map<Price, std::list<OrderPointer>>` | sorted price levels, FIFO within a level | O(log L) to find a level |
| `std::unordered_map<OrderId, {order, iterator}>` | direct lookup for cancel/modify | O(1) average |
| `std::list` per level | stable iterators, O(1) erase anywhere | one heap node per order |

Both the `std::map` and `std::list` are node-based, so every order costs heap allocations and the nodes are scattered in memory. That is the starting point for the performance work below.

## Performance

Benchmark: _to be added._ The plan is a replay of 1M mixed adds, cancels and crossing orders on one core, reporting throughput and p50/p99 latency per operation.

## Next steps

- Investigate tail (p99) latency: replace per-order heap allocation with a pool allocator, count allocations, and read hardware cache-miss counters to tell allocation cost and cache misses apart.
- Unit tests for matching, FAK cancellation, modify and validation.
