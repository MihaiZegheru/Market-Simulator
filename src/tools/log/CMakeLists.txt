add_library(log
    log.cpp
)

target_include_directories(log PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(log PUBLIC common)
