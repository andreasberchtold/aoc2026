// Advent of Code 2026 - Day 1
// https://adventofcode.com/2026/day/1
//
// To do:
//   1. Put the puzzle title into .title at the bottom of this file.
//   2. Copy the example input and the expected answer(s) from the puzzle text
//      into .examples - the GUI's "Check examples" button then verifies them.
//   3. Implement part1() and part2(). Return {} while a part is not done yet.
//
// Your personal puzzle input belongs in inputs/day01.txt
// (the GUI's "Save clipboard as input" button creates that file for you).

#include "aoc/day.hpp"
#include "aoc/parse.hpp"

#include <iostream> // whatever you write to std::cout shows up in the GUI's output panel
#include <string_view>

namespace {

aoc::Answer part1([[maybe_unused]] std::string_view input)
{
    // e.g. for (std::string_view line : aoc::lines(input)) { ... }

    return {}; // {} = not implemented yet; later: return your number or string
}

aoc::Answer part2([[maybe_unused]] std::string_view input)
{
    return {};
}

// Registers this day so that the GUI and the CLI know about it.
const aoc::Registrar registrar{{
    .number = 1,
    .title = "TODO: puzzle title",
    .part1 = part1,
    .part2 = part2,
    .examples = {
        // Paste the example exactly as in the puzzle text, NOT indented:
        //
        // {
        //     .input = R"(
        // first example line
        // second example line
        // )",
        //     .part1 = 0,  // expected answer for part 1 (number or "string")
        //     .part2 = {}, // {} = unknown yet, not checked
        // },
    },
}};

} // namespace
