cmake_minimum_required(VERSION 3.12)

project(sysnet CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Артефакты сборки складываем в bin/ и lib/
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/lib)

include_directories(AFTER ${CMAKE_SOURCE_DIR}/include)

# Флаги зависят от компилятора, а не от ОС:
# /W4 /permissive- понимает только MSVC, -Wall -Wextra — GCC и Clang.
if (MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ws2_32 нужна только на Windows (там живут сокеты Winsock)
if (WIN32)
    link_libraries(ws2_32)
endif()

# Статическая библиотека с классами TcpSocket / TcpClient / TcpServer
add_library(network_lib STATIC src/tcp_socket.cpp)

add_subdirectory(client_server)