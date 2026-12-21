cmake_minimum_required(VERSION 3.20)

project(hbench)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Threads REQUIRED)

add_library(hbench src/timer.cpp)
target_include_directories(hbench PUBLIC include)
target_link_libraries(hbench PUBLIC Threads::Threads)

add_executable(example examples/example.cpp)
target_link_libraries(example PRIVATE hbench)