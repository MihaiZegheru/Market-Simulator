cmake_minimum_required(VERSION 3.10)
project(MarketSimulator)

set(CMAKE_CXX_STANDARD 20)

add_subdirectory(src)

include_directories(${CMAKE_SOURCE_DIR}/src)