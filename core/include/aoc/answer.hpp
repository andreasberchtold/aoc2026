#pragma once

#include <concepts>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace aoc {

// Integer types that may be returned directly as an answer.
// bool and the character types are excluded on purpose: `return 'x';` would
// otherwise silently turn into "120". Return std::string{1, c} for a letter.
template <typename T>
concept AnswerInteger =
    std::integral<T> &&
    !std::same_as<std::remove_cv_t<T>, bool> &&
    !std::same_as<std::remove_cv_t<T>, char> &&
    !std::same_as<std::remove_cv_t<T>, wchar_t> &&
    !std::same_as<std::remove_cv_t<T>, char8_t> &&
    !std::same_as<std::remove_cv_t<T>, char16_t> &&
    !std::same_as<std::remove_cv_t<T>, char32_t>;

// The result of one puzzle part.
//
// It converts implicitly from integers and strings, so inside a solver you can
// simply write `return sum;` or `return "ABC";`.
// A default constructed Answer (`return {};`) means "not implemented yet".
class Answer {
public:
    Answer() = default;

    template <AnswerInteger T>
    Answer(T value) // NOLINT(google-explicit-constructor): implicit on purpose
        : value_{std::to_string(value)}
    {
    }

    Answer(std::string value) : value_{std::move(value)} {}      // NOLINT
    Answer(std::string_view value) : value_{std::string{value}} {} // NOLINT
    Answer(const char* value) : value_{std::string{value}} {}      // NOLINT

    [[nodiscard]] bool has_value() const noexcept { return value_.has_value(); }

    // The answer text, or a placeholder when there is none.
    [[nodiscard]] std::string str() const { return value_.value_or("(not implemented)"); }

    friend bool operator==(const Answer&, const Answer&) = default;

private:
    std::optional<std::string> value_;
};

} // namespace aoc
