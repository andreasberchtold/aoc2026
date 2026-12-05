add_library(aoc_core STATIC
    src/input.cpp
    src/parse.cpp
    src/registry.cpp
    src/runner.cpp
)

target_include_directories(aoc_core PUBLIC include)
target_compile_features(aoc_core PUBLIC cxx_std_23)

# Default folder for puzzle inputs: <project>/inputs (dayNN.txt files).
target_compile_definitions(aoc_core PRIVATE
    AOC_INPUT_DIR="${PROJECT_SOURCE_DIR}/inputs")

aoc_set_warnings(aoc_core)
