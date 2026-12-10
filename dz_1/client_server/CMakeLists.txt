project(client_server)

add_executable(server server.cpp)
add_executable(client client.cpp)

target_link_libraries(server PRIVATE network_lib)
target_link_libraries(client PRIVATE network_lib)
