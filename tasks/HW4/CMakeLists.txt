cmake_minimum_required(VERSION 3.10)
project(MPSCQueue)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_executable(producer 
    producer.cpp
    producer_node.cpp
)

add_executable(consumer 
    consumer.cpp
    consumer_node.cpp
)

target_link_libraries(producer PRIVATE Threads::Threads)
target_link_libraries(consumer PRIVATE Threads::Threads)