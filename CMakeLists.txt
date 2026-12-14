cmake_minimum_required(VERSION 3.16)
project(fshare LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Default to -O2 if no build type is specified
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(fshare
    fshare.cpp
    fshare_scan_engine.cpp
    fshare_udp_broadcast.cpp
    fshare_progress.cpp
)

# Resolves #include <fshare_*.hpp> from the project root (or include/ if you move them later)
target_include_directories(fshare PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Enforce 64-bit file offsets on 32-bit ARMv7 (J2) across all translation units
target_compile_definitions(fshare PRIVATE _FILE_OFFSET_BITS=64)

target_compile_options(fshare PRIVATE -Wall -Wextra -O2)