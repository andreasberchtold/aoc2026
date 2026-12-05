#include "aoc/parse.hpp"

namespace aoc {

namespace {
constexpr std::string_view whitespace = " \t\r\n\v\f";
}

std::string_view trim(std::string_view text)
{
    const auto first = text.find_first_not_of(whitespace);
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(whitespace);
    return text.substr(first, last - first + 1);
}

std::vector<std::string_view> lines(std::string_view text)
{
    std::vector<std::string_view> result;
    std::size_t start = 0;
    while (start < text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string_view::npos) {
            end = text.size();
        }
        std::string_view line = text.substr(start, end - start);
        if (line.ends_with('\r')) {
            line.remove_suffix(1);
        }
        result.push_back(line);
        start = end + 1;
    }
    return result;
}

std::vector<std::string_view> split(std::string_view text, std::string_view delimiter)
{
    if (delimiter.empty()) {
        throw std::invalid_argument("split: delimiter must not be empty");
    }

    std::vector<std::string_view> parts;
    std::size_t start = 0;
    while (true) {
        const std::size_t pos = text.find(delimiter, start);
        if (pos == std::string_view::npos) {
            parts.push_back(text.substr(start));
            return parts;
        }
        parts.push_back(text.substr(start, pos - start));
        start = pos + delimiter.size();
    }
}

std::vector<std::string_view> split(std::string_view text, char delimiter)
{
    return split(text, std::string_view{&delimiter, 1});
}

std::vector<std::string_view> words(std::string_view text)
{
    std::vector<std::string_view> result;
    std::size_t pos = text.find_first_not_of(whitespace);
    while (pos != std::string_view::npos) {
        std::size_t end = text.find_first_of(whitespace, pos);
        if (end == std::string_view::npos) {
            end = text.size();
        }
        result.push_back(text.substr(pos, end - pos));
        pos = text.find_first_not_of(whitespace, end);
    }
    return result;
}

} // namespace aoc
