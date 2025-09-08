add_library(market_server
    market_server.cpp
)

target_include_directories(market_server PUBLIC 
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(market_server PUBLIC 
    pthread
    matching_engine 
    common 
    log
    order_service
    data_service
)
