cmake_minimum_required(VERSION 3.22)
project(sensor_gateway VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
add_library(sg_warnings INTERFACE)
target_compile_options(sg_warnings INTERFACE -Wall -Wextra -Wpedantic)

if (BUILD_TESTING)
    add_subdirectory(tests)
endif ()

