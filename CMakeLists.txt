cmake_minimum_required(VERSION 3.10)
project(Market-Simulator)

set(CMAKE_CXX_STANDARD 20)

add_executable(marketsim
    main.cpp
    matching_engine.cpp
)

enable_testing()
find_package(GTest REQUIRED)

# Unit tests
add_executable(unit_tests
    matching_engine_test.cpp
    matching_engine.cpp
)

target_link_libraries(unit_tests
    GTest::GTest
    GTest::Main
    pthread
)

add_test(NAME MatchingTests COMMAND unit_tests)
