cmake_minimum_required(VERSION 3.29)
project(seti)

set(CMAKE_CXX_STANDARD 20)
add_executable(seti
        osi/transport/simple_client.cpp
        osi/transport/simple_server.cpp
)
target_link_libraries(seti PRIVATE ws2_32)
