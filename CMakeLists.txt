cmake_minimum_required(VERSION 3.20)

project(hbench)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include_directories(include)

add_executable(
    hbench
    src/main.cpp
    src/timer.cpp
)
find_package(Threads REQUIRED)
target_link_libraries(hbench PRIVATE Threads::Threads)