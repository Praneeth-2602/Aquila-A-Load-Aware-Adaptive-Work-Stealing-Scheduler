cmake_minimum_required(VERSION 3.20)
project(aquila LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# =========================
# Aquila Library
# =========================
add_library(aquila
    src/task/task.cpp
    src/scheduler/scheduler.cpp
    src/scheduler/metrics.cpp
)

target_include_directories(aquila
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include
)

if (MSVC)
    target_compile_options(aquila PRIVATE /W4)
else()
    target_compile_options(aquila PRIVATE -Wall -Wextra -Wpedantic)
endif()

# =========================
# Demo Executable
# =========================
add_executable(demo
    src/main.cpp
)

target_link_libraries(demo PRIVATE aquila)
