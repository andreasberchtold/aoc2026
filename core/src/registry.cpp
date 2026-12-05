#include "aoc/registry.hpp"

#include "aoc/input.hpp"

#include <format>
#include <map>
#include <utility>

namespace aoc {

namespace {

// Function-local statics instead of global variables: the Registrar objects in
// the day files run during static initialization, in an unspecified order
// across files. A function-local static is created on first use, so it is
// guaranteed to exist when the first Registrar needs it
// (avoids the "static initialization order fiasco").
std::map<int, Day>& days()
{
    static std::map<int, Day> instance;
    return instance;
}

std::vector<std::string>& errors()
{
    static std::vector<std::string> instance;
    return instance;
}

} // namespace

Registrar::Registrar(Day day)
{
    if (day.number < 1 || day.number > 25) {
        errors().push_back(std::format("Day \"{}\" has invalid number {} (must be 1-25).",
                                       day.title, day.number));
        return;
    }

    // Allow examples written as R"(
    // ...)" - i.e. starting with a newline right after the opening R"(.
    for (Example& example : day.examples) {
        example.input = normalize_newlines(example.input);
        if (example.input.starts_with('\n')) {
            example.input.erase(0, 1);
        }
    }

    const int number = day.number;
    const bool inserted = days().try_emplace(number, std::move(day)).second;
    if (!inserted) {
        errors().push_back(std::format("Day {} is registered twice - check your day files.", number));
    }
}

const Day* find_day(int number)
{
    const auto it = days().find(number);
    return it != days().end() ? &it->second : nullptr;
}

std::vector<const Day*> all_days()
{
    std::vector<const Day*> result;
    result.reserve(days().size());
    for (const auto& [number, day] : days()) {
        result.push_back(&day);
    }
    return result; // std::map is ordered, so this is sorted by number
}

const std::vector<std::string>& registration_errors()
{
    return errors();
}

} // namespace aoc
