cmake_minimum_required(VERSION 3.10)
project(CryptoMatchingEngine)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

# Source files
file(GLOB ENGINE_SOURCES
    src/engine/*.cpp
)

file(GLOB NETWORK_SOURCES
    src/network/*.cpp
)

file(GLOB UTILS_SOURCES
    src/utils/*.cpp
)

# Main executable
add_executable(matching_engine 
    src/main.cpp
    ${ENGINE_SOURCES}
    ${NETWORK_SOURCES}
    ${UTILS_SOURCES}
)

# Link pthread
find_package(Threads REQUIRED)
target_link_libraries(matching_engine Threads::Threads)

# Try to find and link Protobuf (optional)
find_package(Protobuf QUIET)
if(Protobuf_FOUND)
    include_directories(${PROTOBUF_INCLUDE_DIRS})
    file(GLOB PROTO_FILES proto/*.proto)
    if(PROTO_FILES)
        protobuf_generate_cpp(PROTO_SRCS PROTO_HDRS ${PROTO_FILES})
        add_library(proto_lib ${PROTO_SRCS} ${PROTO_HDRS})
        target_link_libraries(matching_engine proto_lib ${PROTOBUF_LIBRARIES})
    endif()
endif()

# Tests (optional, requires Google Test)
option(BUILD_TESTS "Build tests" ON)
if(BUILD_TESTS)
    find_package(GTest QUIET)
    if(GTEST_FOUND)
        enable_testing()
        
        # Unit tests
        add_executable(test_order_book
            tests/unit/test_order_book.cpp
            ${ENGINE_SOURCES}
        )
        target_link_libraries(test_order_book 
            GTest::GTest 
            GTest::Main
            Threads::Threads
        )
        add_test(NAME test_order_book COMMAND test_order_book)
        
    else()
        message(STATUS "Google Test not found, skipping tests")
    endif()
endif()

# Benchmarks (optional)
option(BUILD_BENCHMARKS "Build benchmarks" OFF)
if(BUILD_BENCHMARKS AND EXISTS ${CMAKE_SOURCE_DIR}/benchmarks)
    add_subdirectory(benchmarks)
endif()