add_library(common
    common.cpp
)

target_include_directories(matching_engine PUBLIC ${CMAKE_SOURCE_DIR}/src)
