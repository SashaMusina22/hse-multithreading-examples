cmake_minimum_required(VERSION 3.14)
project(HW2)

set(CMAKE_CXX_STANDARD 17)

# gtest
add_subdirectory(googletest-main)

enable_testing()

add_executable(
    ApplyFunctionTest
    ApplyFunctionTest.cpp
)

target_link_libraries(
    ApplyFunctionTest
    gtest_main
)

include(GoogleTest)
gtest_discover_tests(ApplyFunctionTest)

# benchmark
add_subdirectory(benchmark)

add_executable(
    ApplyFunctionBenchmark
    ApplyFunctionBenchmark.cpp
)

target_link_libraries(
    ApplyFunctionBenchmark
    benchmark::benchmark
)