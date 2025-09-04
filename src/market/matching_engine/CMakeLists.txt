add_library(matching_engine
    matching_engine.cpp
)

target_include_directories(matching_engine PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(matching_engine PUBLIC common log)
