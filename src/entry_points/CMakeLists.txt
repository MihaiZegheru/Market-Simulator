add_executable(server
    server.cpp
)

target_link_libraries(server PRIVATE market_server log)

add_executable(client
    client.cpp
)

target_link_libraries(client PRIVATE market_client)

set_target_properties(server client PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
