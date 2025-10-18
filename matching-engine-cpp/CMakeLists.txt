project(CryptoMatchingEngine)

set(CMAKE_CXX_STANDARD 17)

include_directories(include)

file(GLOB SOURCES
    src/main.cpp
    src/engine/*.cpp
    src/network/*.cpp
    src/utils/*.cpp
)

add_executable(matching_engine ${SOURCES})

# Add tests
enable_testing()
add_subdirectory(tests)

# Add benchmarks
add_subdirectory(benchmarks)

# Add proto files
find_package(Protobuf REQUIRED)
include_directories(${PROTOBUF_INCLUDE_DIRS})
file(GLOB PROTO_FILES proto/*.proto)
protobuf_generate_cpp(PROTO_SRCS PROTO_HDRS ${PROTO_FILES})
add_library(proto_lib ${PROTO_SRCS} ${PROTO_HDRS})
target_link_libraries(matching_engine proto_lib)

# Find dependencies
include(cmake/modules/FindDeps.cmake)