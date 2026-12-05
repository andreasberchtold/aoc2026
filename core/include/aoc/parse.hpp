#pragma once

// Small, general purpose text helpers for reading puzzle input.
//
// All functions return std::string_view pieces that point INTO the original
// text - no copies are made. That is fast, but it also means: the views are
// only valid as long as the original string lives. (Inside a solver the input
// lives for the whole call, so you are fine.)

#include <charconv>
#include <concepts>
#include <format>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <vector>

namespace aoc {

// Removes leading and trailing whitespace (spaces, tabs, newlines).
[[nodiscard]] std::string_view trim(std::string_view text);

// Splits text into lines. A trailing newline at the very end does NOT produce
// an extra empty line; empty lines in the middle are kept. "\r" is stripped.
[[nodiscard]] std::vector<std::string_view> lines(std::string_view text);

// Splits at every occurrence of `delimiter`. Empty pieces are kept,
// e.g. split("a,,b", ",") -> {"a", "", "b"}.
[[nodiscard]] std::vector<std::string_view> split(std::string_view text, std::string_view delimiter);
[[nodiscard]] std::vector<std::string_view> split(std::string_view text, char delimiter);

// Splits at any run of whitespace and drops empty pieces,
// e.g. words("  a  b\tc ") -> {"a", "b", "c"}.
[[nodiscard]] std::vector<std::string_view> words(std::string_view text);

// Converts text to an integer. Surrounding whitespace and a leading '+' are
// allowed. Throws std::invalid_argument if the text is not a valid integer.
//   auto x = aoc::to_int(" 42 ");          // long long
//   auto y = aoc::to_int<int>("-7");      // int
template <std::integral T = long long>
[[nodiscard]] T to_int(std::string_view text)
{
    std::string_view s = trim(text);
    if (!s.empty() && s.front() == '+') {
        s.remove_prefix(1);
    }

    T value{};
    const char* const begin = s.data();
    const char* const end = s.data() + s.size();
    const auto [ptr, ec] = std::from_chars(begin, end, value);

    if (s.empty() || ec != std::errc{} || ptr != end) {
        throw std::invalid_argument(std::format("to_int: \"{}\" is not a valid integer", text));
    }
    return value;
}

} // namespace aoc
