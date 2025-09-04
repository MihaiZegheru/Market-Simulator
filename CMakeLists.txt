cmake_minimum_required(VERSION 3.10)
project(MarketSimulator)

set(CMAKE_CXX_STANDARD 20)

string(REPLACE "\\" "/" PROJECT_SOURCE_DIR ${CMAKE_SOURCE_DIR}/src)
add_compile_definitions(PROJECT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")

add_subdirectory(src)

include_directories(${CMAKE_SOURCE_DIR}/src)


