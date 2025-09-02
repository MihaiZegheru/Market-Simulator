cmake_minimum_required(VERSION 3.10)
project(Market-Simulator)

set(CMAKE_CXX_STANDARD 20)

set(SRC_DIR ${CMAKE_SOURCE_DIR}/src)
set(MATCHING_ENGINE_DIR ${SRC_DIR}/matching_engine)
set(TOOLS_DIR ${CMAKE_SOURCE_DIR}/tools)
set(SERVER_DIR ${SRC_DIR}/server)
set(CLIENT_DIR ${SRC_DIR}/client)
set(COMMON_DIR ${SRC_DIR}/common)

include_directories(
    ${COMMON_DIR}
    ${MATCHING_ENGINE_DIR}
)

# Create server exe
add_executable(market
    ${SERVER_DIR}/server.cpp
    ${COMMON_DIR}/common.cpp
    ${MATCHING_ENGINE_DIR}/matching_engine.cpp
)

# Create client exe
add_executable(client
    ${CLIENT_DIR}/client.cpp
    ${COMMON_DIR}/common.cpp
)

enable_testing()
find_package(GTest REQUIRED)

add_executable(unit_tests
    ${MATCHING_ENGINE_DIR}/matching_engine_test.cpp
    ${MATCHING_ENGINE_DIR}/matching_engine.cpp
)

target_link_libraries(unit_tests
    GTest::GTest
    GTest::Main
    pthread
)

add_test(NAME MatchingTests COMMAND unit_tests)