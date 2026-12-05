// Command line runner - handy for quick runs, debugging and `ctest`.
//
//   aoc_cli --list
//   aoc_cli 3                      run day 3 (both parts) on inputs/day03.txt
//   aoc_cli 3 --part 2             only part 2
//   aoc_cli 3 --input other.txt    use another input file
//   aoc_cli 3 --example 1          run on the first registered example
//   aoc_cli --check-examples [3]   verify examples (all days, or day 3)

#include "aoc/input.hpp"
#include "aoc/registry.hpp"
#include "aoc/runner.hpp"

#include <charconv>
#include <filesystem>
#include <format>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace {

void print_usage()
{
    std::cout << "Usage:\n"
                 "  aoc_cli --list\n"
                 "  aoc_cli <day> [--part 1|2] [--input <file> | --example <n>]\n"
                 "  aoc_cli --check-examples [<day>]\n";
}

std::optional<int> parse_number(std::string_view text)
{
    int value = 0;
    const auto [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (ec != std::errc{} || ptr != text.data() + text.size()) {
        return std::nullopt;
    }
    return value;
}

void print_registration_errors()
{
    for (const std::string& error : aoc::registration_errors()) {
        std::cerr << "Registration error: " << error << '\n';
    }
}

int list_days()
{
    const auto days = aoc::all_days();
    if (days.empty()) {
        std::cout << "No days registered yet.\n";
    }
    for (const aoc::Day* day : days) {
        std::cout << std::format("Day {:2}  {}  ({} example(s))\n", day->number, day->title,
                                 day->examples.size());
    }
    return 0;
}

int check_examples(std::optional<int> only_day)
{
    int failures = 0;
    for (const aoc::Day* day : aoc::all_days()) {
        if (only_day && day->number != *only_day) {
            continue;
        }
        for (const aoc::ExampleCheck& check : aoc::check_examples(*day, aoc::OutputMode::PassThrough)) {
            std::cout << std::format("Day {:2} example {} part {}: {:<15}", day->number, check.index + 1,
                                     static_cast<int>(check.part), aoc::to_string(check.status));
            switch (check.status) {
            case aoc::ExampleStatus::Passed:
                std::cout << std::format(" {}  ({})", check.result.answer.str(),
                                         aoc::format_duration(check.result.elapsed));
                break;
            case aoc::ExampleStatus::Failed:
                std::cout << std::format(" got {}, expected {}", check.result.answer.str(),
                                         check.expected.str());
                ++failures;
                break;
            case aoc::ExampleStatus::Error:
                std::cout << " " << check.result.error;
                ++failures;
                break;
            case aoc::ExampleStatus::NotImplemented:
                break;
            }
            std::cout << '\n';
        }
    }
    std::cout << (failures == 0 ? "All checked examples OK.\n"
                                : std::format("{} example check(s) failed.\n", failures));
    return failures == 0 ? 0 : 1;
}

struct RunOptions {
    int day = 0;
    std::vector<aoc::Part> parts{aoc::Part::One, aoc::Part::Two};
    std::optional<std::filesystem::path> input_file;
    std::optional<int> example; // 1-based
};

int run_day(const RunOptions& options)
{
    const aoc::Day* day = aoc::find_day(options.day);
    if (day == nullptr) {
        std::cerr << std::format("Day {} is not registered. Did you create days/day{:02}.cpp?\n",
                                 options.day, options.day);
        return 1;
    }

    std::string input;
    const aoc::Example* example = nullptr;
    if (options.example) {
        const int n = *options.example;
        if (n < 1 || n > static_cast<int>(day->examples.size())) {
            std::cerr << std::format("Day {} has {} example(s); --example {} does not exist.\n",
                                     day->number, day->examples.size(), n);
            return 1;
        }
        example = &day->examples[static_cast<std::size_t>(n - 1)];
        input = example->input;
    } else {
        const auto path = options.input_file.value_or(aoc::default_input_dir() /
                                                      aoc::input_file_name(day->number));
        auto text = aoc::read_text_file(path);
        if (!text) {
            std::cerr << "Cannot read input file " << path.string() << '\n';
            return 1;
        }
        input = std::move(*text);
    }

    std::cout << std::format("Day {}: {}\n", day->number, day->title);
    for (const aoc::Part part : options.parts) {
        const aoc::RunResult result = aoc::run_part(*day, part, input, aoc::OutputMode::PassThrough);
        std::cout << std::format("Part {}: ", static_cast<int>(part));
        if (!result.ok()) {
            std::cout << "ERROR: " << result.error << '\n';
            continue;
        }
        std::cout << std::format("{}  ({})", result.answer.str(), aoc::format_duration(result.elapsed));
        if (example != nullptr) {
            const aoc::Answer& expected = (part == aoc::Part::One) ? example->part1 : example->part2;
            if (expected.has_value() && result.answer.has_value()) {
                std::cout << (result.answer == expected ? "  [matches example]"
                                                        : std::format("  [expected {}]", expected.str()));
            }
        }
        std::cout << '\n';
    }
    return 0;
}

} // namespace

int main(int argc, char* argv[])
{
    const std::vector<std::string_view> args(argv + 1, argv + argc);
    print_registration_errors();

    if (args.empty() || args[0] == "--help" || args[0] == "-h") {
        print_usage();
        return args.empty() ? 1 : 0;
    }
    if (args[0] == "--list") {
        return list_days();
    }
    if (args[0] == "--check-examples") {
        std::optional<int> day;
        if (args.size() > 1) {
            day = parse_number(args[1]);
            if (!day) {
                print_usage();
                return 1;
            }
        }
        return check_examples(day);
    }

    RunOptions options;
    if (const auto day = parse_number(args[0])) {
        options.day = *day;
    } else {
        print_usage();
        return 1;
    }

    for (std::size_t i = 1; i < args.size(); ++i) {
        const std::string_view arg = args[i];
        const bool has_value = i + 1 < args.size();
        if (arg == "--part" && has_value) {
            const auto part = parse_number(args[++i]);
            if (part != 1 && part != 2) {
                print_usage();
                return 1;
            }
            options.parts = {static_cast<aoc::Part>(*part)};
        } else if (arg == "--input" && has_value) {
            options.input_file = std::filesystem::path{args[++i]};
        } else if (arg == "--example" && has_value) {
            options.example = parse_number(args[++i]);
            if (!options.example) {
                print_usage();
                return 1;
            }
        } else {
            print_usage();
            return 1;
        }
    }
    return run_day(options);
}
