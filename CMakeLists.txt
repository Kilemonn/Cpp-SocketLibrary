cmake_minimum_required(VERSION 3.20)

set(PROJECT_NAME CppSocketLibrary)
project(CppSocketLibrary VERSION 0.7.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(GNUInstallDirs)

set(SOURCE
        src/cpp_socket_lib/address/socket_address.cpp
        
        src/cpp_socket_lib/socket/ipc/stream_ipc_socket.cpp
        src/cpp_socket_lib/socket/ipc/datagram_ipc_socket.cpp
        src/cpp_socket_lib/socket/ipc/ipc_server_socket.cpp
        src/cpp_socket_lib/socket/ipc/ipc_socket.cpp

        src/cpp_socket_lib/socket/socket.cpp
        src/cpp_socket_lib/socket/udp_socket.cpp
        src/cpp_socket_lib/socket/connection_oriented_socket.cpp
        src/cpp_socket_lib/socket/tcp_server_socket.cpp
        src/cpp_socket_lib/socket/tcp_socket.cpp

        src/cpp_socket_lib/socket_exceptions/socket_error.cpp
)

# Project Configuration - Adding as a lib
add_library(${PROJECT_NAME} STATIC ${SOURCE})

target_include_directories(${PROJECT_NAME}
        PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

add_subdirectory(tests)
