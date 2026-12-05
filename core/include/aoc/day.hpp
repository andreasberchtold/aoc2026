#pragma once

// Everything a day file needs to describe and register itself.

#include "aoc/answer.hpp"

#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace aoc {

// A solver takes the whole puzzle input as text and returns the answer.
using Solver = std::function<Answer(std::string_view input)>;

// An example from the puzzle text with the answers the puzzle text gives.
// Leave an answer as {} if you do not know it (yet) - it is then not checked.
struct Example {
    std::string input{};
    Answer part1{};
    Answer part2{};
};

// Description of one day. Fill it with designated initializers, in this order:
//   { .number = 3, .title = "...", .part1 = part1, .part2 = part2, .examples = {...} }
struct Day {
    int number = 0;
    std::string title{};
    Solver part1{};
    Solver part2{};
    std::vector<Example> examples{};
};

// Registers a day with the global registry when the program starts.
//
// Usage (at namespace scope in your dayNN.cpp):
//     const aoc::Registrar registrar{{ .number = 3, ... }};
//
// The object is constructed before main() runs, which adds the day to the list
// that the GUI and the CLI show. That is why you never have to touch the UI.
class Registrar {
public:
    explicit Registrar(Day day);
};

} // namespace aoc
