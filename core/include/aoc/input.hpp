#pragma once

// Reading and writing puzzle input files.

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace aoc {

// <project>/inputs - where dayNN.txt files are expected by default.
[[nodiscard]] std::filesystem::path default_input_dir();

// "day01.txt", "day02.txt", ...
[[nodiscard]] std::string input_file_name(int day);

// Converts "\r\n" and lone "\r" into "\n" (Windows editors like to add "\r").
[[nodiscard]] std::string normalize_newlines(std::string_view text);

// The file content with normalized newlines (and without UTF-8 BOM), or
// std::nullopt if the file cannot be opened.
[[nodiscard]] std::optional<std::string> read_text_file(const std::filesystem::path& path);

// Writes text to a file, creating parent folders. Returns false on failure.
bool write_text_file(const std::filesystem::path& path, std::string_view text);

} // namespace aoc
