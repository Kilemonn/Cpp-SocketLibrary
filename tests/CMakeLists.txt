cmake_minimum_required(VERSION 3.20)

set(PROJECT_NAME CppSocketLibraryTests)
project(${PROJECT_NAME} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Reference: https://github.com/google/googletest/tree/main/googletest#incorporating-into-an-existing-cmake-project
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)


set(SOURCE
        cpp_socket_lib/address/socket_address_test.cpp

        cpp_socket_lib/socket/ipc/datagram_ipc_socket_test.cpp
        cpp_socket_lib/socket/ipc/ipc_server_socket_test.cpp
        cpp_socket_lib/socket/ipc/stream_ipc_socket_test.cpp

        cpp_socket_lib/socket/scenario_test.cpp
        cpp_socket_lib/socket/tcp_server_socket_test.cpp
        cpp_socket_lib/socket/tcp_socket_test.cpp
        cpp_socket_lib/socket/udp_socket_test.cpp
)

add_executable(${PROJECT_NAME} ${SOURCE})

if(CMAKE_HOST_WIN32)
   target_link_libraries(${PROJECT_NAME} PUBLIC
        gtest_main
        gtest
        CppSocketLibrary # Parent project
    )
endif()

if(CMAKE_HOST_UNIX)
   target_link_libraries(${PROJECT_NAME} PUBLIC
        gtest_main
        gtest
        CppSocketLibrary # Parent project
    )
endif()

# Enable unit testing
enable_testing()

add_test(${PROJECT_NAME} ${PROJECT_NAME})

add_custom_target(check COMMAND ${CMAKE_CTEST_COMMAND} DEPENDS ${PROJECT_NAME})
