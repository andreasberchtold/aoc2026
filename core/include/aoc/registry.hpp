#pragma once

#include "aoc/day.hpp"

#include <string>
#include <vector>

namespace aoc {

// The day with the given number, or nullptr if no such day is registered.
[[nodiscard]] const Day* find_day(int number);

// All registered days, sorted by number.
[[nodiscard]] std::vector<const Day*> all_days();

// Problems found while registering days (duplicate numbers, invalid numbers).
[[nodiscard]] const std::vector<std::string>& registration_errors();

} // namespace aoc
