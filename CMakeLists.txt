cmake_minimum_required(VERSION 3.14)
project(HighPerformanceWebServer VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic -pthread")

# Allow tests to be disabled if necessary
option(BUILD_TESTS "Build tests" ON)

include_directories(include)

# Define source files for the server library
set(SERVER_SOURCES
    src/server.cpp
    src/thread_pool.cpp
    src/http_request.cpp
    src/http_response.cpp
    src/logger.cpp
)

# Create a static library for the core server functionality
# This makes it easy to link against in tests
add_library(webserver_core ${SERVER_SOURCES})

# Create the main executable
add_executable(http_server src/main.cpp)
target_link_libraries(http_server PRIVATE webserver_core)

if(BUILD_TESTS)
    enable_testing()
    
    include(FetchContent)
    FetchContent_Declare(
      googletest
      URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
    )
    # For Windows: Prevent overriding the parent project's compiler/linker settings
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    # Add test executable
    add_executable(server_tests tests/test_http_parser.cpp tests/test_thread_pool.cpp)
    target_link_libraries(server_tests PRIVATE webserver_core GTest::gtest_main)
    add_test(NAME ServerTests COMMAND server_tests)
endif()
