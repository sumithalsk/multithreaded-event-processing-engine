cmake_minimum_required(VERSION 3.16)
project(multithreaded_event_processing_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(event_engine
    src/main.cpp
    src/engine.cpp
)

target_include_directories(event_engine PRIVATE include)
