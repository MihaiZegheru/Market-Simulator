cmake_minimum_required(VERSION 3.10)
project(Market-Simulator)

set(CMAKE_CXX_STANDARD 20)

set(TOOLS_DIR ${CMAKE_SOURCE_DIR}/tools)
set(SRC_DIR ${CMAKE_SOURCE_DIR}/src)

set(ENTRY_POINTS_DIR ${SRC_DIR}/entry_points)

set(MARKET_DIR ${SRC_DIR}/market)
set(MARKET_MATCHING_ENGINE_DIR ${MARKET_DIR}/matching_engine)
set(MARKET_SERVER_DIR ${MARKET_DIR}/server)
set(MARKET_CLIENT_DIR ${MARKET_DIR}/client)
set(MARKET_COMMON_DIR ${MARKET_DIR}/common)

include_directories(
    ${MARKET_MATCHING_ENGINE_DIR}
    ${MARKET_SERVER_DIR}
    ${MARKET_CLIENT_DIR}
    ${MARKET_COMMON_DIR}
)


# TODO(b/0010): Move the server main to entry_points.

# Create server exe
add_executable(market_server
    ${MARKET_SERVER_DIR}/server.cpp
    ${MARKET_COMMON_DIR}/common.cpp
    ${MARKET_MATCHING_ENGINE_DIR}/matching_engine.cpp
)

# Create client exe
add_executable(market_client
    ${ENTRY_POINTS_DIR}/client.cpp
    ${MARKET_CLIENT_DIR}/market_client.cpp
    ${MARKET_COMMON_DIR}/common.cpp
)

enable_testing()
find_package(GTest REQUIRED)

add_executable(unit_tests
    ${MARKET_MATCHING_ENGINE_DIR}/matching_engine_test.cpp
    ${MARKET_MATCHING_ENGINE_DIR}/matching_engine.cpp
)

target_link_libraries(unit_tests
    GTest::GTest
    GTest::Main
    pthread
)

add_test(NAME MatchingTests COMMAND unit_tests)
