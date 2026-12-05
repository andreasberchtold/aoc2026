#pragma once

// Runs solvers, measures time and captures what they print.
// Shared by the GUI and the CLI.

#include "aoc/answer.hpp"
#include "aoc/day.hpp"

#include <chrono>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace aoc {

enum class Part { One = 1, Two = 2 };

enum class OutputMode {
    Capture,     // collect std::cout / std::cerr output into RunResult::output (GUI)
    PassThrough, // leave the streams alone (CLI)
};

struct RunResult {
    Answer answer{};                     // empty if the part is not implemented
    std::chrono::nanoseconds elapsed{};  // time spent inside the solver
    std::string output{};                // captured output (OutputMode::Capture only)
    std::string error{};                 // message of an uncaught exception

    [[nodiscard]] bool ok() const noexcept { return error.empty(); }
};

// Runs one part of a day on the given input. Exceptions thrown by the solver
// are caught and reported in RunResult::error.
[[nodiscard]] RunResult run_part(const Day& day, Part part, std::string_view input,
                                 OutputMode mode = OutputMode::Capture);

enum class ExampleStatus { Passed, Failed, NotImplemented, Error };

struct ExampleCheck {
    std::size_t index = 0;   // 0-based index into Day::examples
    Part part = Part::One;
    Answer expected{};
    RunResult result{};
    ExampleStatus status = ExampleStatus::NotImplemented;
};

// Runs every example that has an expected answer and compares the results.
[[nodiscard]] std::vector<ExampleCheck> check_examples(const Day& day,
                                                       OutputMode mode = OutputMode::Capture);

// "850 ns", "12.3 us", "4.56 ms", "1.234 s"
[[nodiscard]] std::string format_duration(std::chrono::nanoseconds duration);

[[nodiscard]] std::string_view to_string(ExampleStatus status);

} // namespace aoc
