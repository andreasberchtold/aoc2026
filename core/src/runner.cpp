#include "aoc/runner.hpp"

#include <exception>
#include <format>
#include <iostream>
#include <optional>
#include <sstream>

namespace aoc {

namespace {

// RAII helper: while an OutputCapture object exists, everything written to
// std::cout, std::cerr and std::clog goes into an internal buffer instead.
// The destructor restores the original streams - even if an exception is thrown.
class OutputCapture {
public:
    OutputCapture()
        : old_cout_{std::cout.rdbuf(buffer_.rdbuf())},
          old_cerr_{std::cerr.rdbuf(buffer_.rdbuf())},
          old_clog_{std::clog.rdbuf(buffer_.rdbuf())}
    {
    }

    ~OutputCapture()
    {
        std::cout.rdbuf(old_cout_);
        std::cerr.rdbuf(old_cerr_);
        std::clog.rdbuf(old_clog_);
    }

    OutputCapture(const OutputCapture&) = delete;
    OutputCapture& operator=(const OutputCapture&) = delete;

    [[nodiscard]] std::string text() const { return buffer_.str(); }

private:
    std::ostringstream buffer_; // declared first => constructed before the members below
    std::streambuf* old_cout_;
    std::streambuf* old_cerr_;
    std::streambuf* old_clog_;
};

} // namespace

RunResult run_part(const Day& day, Part part, std::string_view input, OutputMode mode)
{
    RunResult result;
    const Solver& solver = (part == Part::One) ? day.part1 : day.part2;
    if (!solver) {
        return result; // no solver function set => "not implemented"
    }

    std::optional<OutputCapture> capture;
    if (mode == OutputMode::Capture) {
        capture.emplace();
    }

    const auto start = std::chrono::steady_clock::now();
    try {
        result.answer = solver(input);
    } catch (const std::exception& e) {
        result.error = e.what();
        if (result.error.empty()) {
            result.error = "exception without message";
        }
    } catch (...) {
        result.error = "unknown exception (not derived from std::exception)";
    }
    result.elapsed = std::chrono::steady_clock::now() - start;

    if (capture) {
        result.output = capture->text();
    }
    return result;
}

std::vector<ExampleCheck> check_examples(const Day& day, OutputMode mode)
{
    std::vector<ExampleCheck> checks;
    for (std::size_t i = 0; i < day.examples.size(); ++i) {
        const Example& example = day.examples[i];
        for (const Part part : {Part::One, Part::Two}) {
            const Answer& expected = (part == Part::One) ? example.part1 : example.part2;
            if (!expected.has_value()) {
                continue; // nothing to compare against
            }

            ExampleCheck check;
            check.index = i;
            check.part = part;
            check.expected = expected;
            check.result = run_part(day, part, example.input, mode);

            if (!check.result.ok()) {
                check.status = ExampleStatus::Error;
            } else if (!check.result.answer.has_value()) {
                check.status = ExampleStatus::NotImplemented;
            } else if (check.result.answer == expected) {
                check.status = ExampleStatus::Passed;
            } else {
                check.status = ExampleStatus::Failed;
            }
            checks.push_back(std::move(check));
        }
    }
    return checks;
}

std::string format_duration(std::chrono::nanoseconds duration)
{
    const auto ns = static_cast<double>(duration.count());
    if (ns < 1e3) {
        return std::format("{} ns", duration.count());
    }
    if (ns < 1e6) {
        return std::format("{:.1f} us", ns / 1e3);
    }
    if (ns < 1e9) {
        return std::format("{:.2f} ms", ns / 1e6);
    }
    return std::format("{:.3f} s", ns / 1e9);
}

std::string_view to_string(ExampleStatus status)
{
    switch (status) {
    case ExampleStatus::Passed: return "passed";
    case ExampleStatus::Failed: return "FAILED";
    case ExampleStatus::NotImplemented: return "not implemented";
    case ExampleStatus::Error: return "ERROR";
    }
    return "?";
}

} // namespace aoc
