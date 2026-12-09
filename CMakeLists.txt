cmake_minimum_required(VERSION 4.1)
project(matchingEngine_OrderBook)

set(CMAKE_CXX_STANDARD 20)

add_executable(matchingEngine_OrderBook orderBook.cpp)

add_executable(orderbook_bench bench.cpp)
