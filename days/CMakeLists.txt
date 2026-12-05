# Every days/dayNN.cpp is picked up automatically - no need to edit this file.
# CONFIGURE_DEPENDS makes CMake notice new files on the next build.
file(GLOB AOC_DAY_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/day*.cpp")

# An OBJECT library (instead of a static library) on purpose: the day files
# register themselves through global objects that nothing references by name.
# A linker would drop such files from a static library; object files that are
# linked directly into the executables are always kept.
add_library(aoc_days OBJECT ${AOC_DAY_SOURCES})
target_link_libraries(aoc_days PUBLIC aoc_core)

aoc_set_warnings(aoc_days)
