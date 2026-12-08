cmake_minimum_required(VERSION 3.22)
project(sensor_gateway VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(sg_warnings INTERFACE)
target_compile_options(sg_warnings INTERFACE
        -Wall -Wextra -Wpedantic
        -Wshadow -Wnon-virtual-dtor -Wold-style-cast
        -Wcast-align -Wunused -Woverloaded-virtual
        -Wconversion -Wsign-conversion -Wnull-dereference
        -Wdouble-promotion -Wformat=2
        -Werror=return-type
)

add_library(sg_common INTERFACE)
target_include_directories(sg_common INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/common/include
)

set(SG_HAL_SOURCES
        hal/src/posix/unique_fd.cpp
)
add_library(sg_hal STATIC ${SG_HAL_SOURCES})
target_include_directories(sg_hal PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/hal/include)

target_link_libraries(sg_hal PRIVATE sg_warnings)
target_link_libraries(sg_hal PUBLIC sg_common)

include(CTest)

if (BUILD_TESTING)
    add_subdirectory(tests)
endif ()

