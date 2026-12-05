add_executable(aoc_cli main.cpp)
target_link_libraries(aoc_cli PRIVATE aoc_days aoc_core)
aoc_set_warnings(aoc_cli)
