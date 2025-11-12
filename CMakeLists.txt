cmake_minimum_required(VERSION 3.15)
project(TacticalView VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Windows-specific settings
if(WIN32)
    add_definitions(-D_WIN32_WINNT=0x0601)
    add_definitions(-DWIN32_LEAN_AND_MEAN)
    add_definitions(-DNOMINMAX)
endif()

# Common include directory for shared memory structures
include_directories(${CMAKE_SOURCE_DIR}/include)

# Simulator application (data producer)
add_subdirectory(simulator)

# TacView wrapper application (data consumer/TacView server)
add_subdirectory(tacview_wrapper)

# Optional: Build examples
option(BUILD_EXAMPLES "Build example applications" ON)
if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
