cmake_minimum_required(VERSION 3.10)
project(DFS_Coroutine)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Boost REQUIRED)

add_executable(dfs_coroutine dfs_coroutine.cpp)

target_include_directories(dfs_coroutine PRIVATE ${Boost_INCLUDE_DIRS})

target_link_libraries(dfs_coroutine 
    ${Boost_LIBRARIES}
    /opt/homebrew/lib/libboost_coroutine.a
    /opt/homebrew/lib/libboost_context.a
)

target_compile_options(dfs_coroutine PRIVATE -Wall -Wextra)