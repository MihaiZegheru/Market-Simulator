add_library(market_client
    market_client.cpp
    order_agent.cpp
    book_listener_agent.cpp
)

target_include_directories(market_client PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(market_client PUBLIC common log pthread)
