cmake_minimum_required(VERSION 3.21)

project(AdventOfCode2026
    VERSION 1.0
    DESCRIPTION "Advent of Code 2026 in modern C++ with a Qt runner"
    LANGUAGES CXX)

# --- Language standard -------------------------------------------------------
# C++23: gives you std::print, std::ranges::to, views::zip/enumerate/chunk, ...
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# All executables end up in <build>/bin (makes debugging/launching simple).
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

option(AOC_BUILD_GUI "Build the Qt GUI runner (needs Qt 6.5+)" ON)

include(cmake/CompilerWarnings.cmake)

add_subdirectory(core)   # framework: day registry, runner, parse helpers
add_subdirectory(days)   # your solutions: one dayNN.cpp per puzzle
add_subdirectory(cli)    # command line runner (no Qt needed)

if(AOC_BUILD_GUI)
    add_subdirectory(gui)
endif()

# `ctest` runs every example you registered in your day files.
enable_testing()
add_test(NAME examples COMMAND aoc_cli --check-examples)
