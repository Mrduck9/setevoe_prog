project(client_server)

# HTTP-сервер
add_executable(http_server http_server.cpp)

target_link_libraries(http_server PRIVATE network_lib)