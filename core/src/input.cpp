#include "aoc/input.hpp"

#include <format>
#include <fstream>
#include <sstream>
#include <system_error>

#ifndef AOC_INPUT_DIR
#define AOC_INPUT_DIR "inputs"
#endif

namespace aoc {

std::filesystem::path default_input_dir()
{
    return std::filesystem::path{AOC_INPUT_DIR};
}

std::string input_file_name(int day)
{
    return std::format("day{:02}.txt", day);
}

std::string normalize_newlines(std::string_view text)
{
    std::string result;
    result.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r') {
            result.push_back('\n');
            if (i + 1 < text.size() && text[i + 1] == '\n') {
                ++i; // "\r\n" -> "\n"
            }
        } else {
            result.push_back(text[i]);
        }
    }
    return result;
}

std::optional<std::string> read_text_file(const std::filesystem::path& path)
{
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec)) {
        return std::nullopt;
    }

    std::ifstream file{path, std::ios::binary};
    if (!file) {
        return std::nullopt;
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    std::string text = buffer.str();

    constexpr std::string_view utf8_bom = "\xEF\xBB\xBF";
    if (text.starts_with(utf8_bom)) {
        text.erase(0, utf8_bom.size());
    }
    return normalize_newlines(text);
}

bool write_text_file(const std::filesystem::path& path, std::string_view text)
{
    std::error_code ec;
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path(), ec);
    }

    std::ofstream file{path, std::ios::binary | std::ios::trunc};
    if (!file) {
        return false;
    }
    file.write(text.data(), static_cast<std::streamsize>(text.size()));
    return static_cast<bool>(file);
}

} // namespace aoc
