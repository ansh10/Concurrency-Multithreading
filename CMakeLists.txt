cmake_minimum_required(VERSION 3.10)
project(LockFreeQueue)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -pthread")

include_directories(${CMAKE_SOURCE_DIR}/include)

add_executable(test_queue tests/test_queue.cpp)
add_executable(benchmark benchmarks/benchmark.cpp)

target_link_libraries(test_queue PRIVATE Threads::Threads)
target_link_libraries(benchmark PRIVATE Threads::Threads)

enable_testing()
add_test(NAME QueueTests COMMAND test_queue)
