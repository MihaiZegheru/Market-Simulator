add_library(order_service
    order_service.cpp
)
target_include_directories(order_service PUBLIC
${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(order_service PUBLIC
    pthread
    matching_engine
    common
    log
)

add_library(data_service
    data_service.cpp
)

target_include_directories(data_service PUBLIC
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(data_service PUBLIC
    matching_engine
    common
    log
)
