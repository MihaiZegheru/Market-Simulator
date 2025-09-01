cmake_minimum_required(VERSION 3.10)
project(Market-Simulator)

set(CMAKE_CXX_STANDARD 20)

add_executable(market_sim main.cpp matching_engine.h)
