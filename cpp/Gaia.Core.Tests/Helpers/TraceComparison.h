#pragma once

// Port only: this file has no C# twin. It holds what the matching check's specs share to compare a line the C++ writes
// with the line .NET wrote: the text that is not a number must be the same, and each number must read back as the same
// value, bit for bit, since the C++ does not write numbers with .NET's text (Tommy's decision of December 21, 2026; see
// "Number text: the one loosened rule" in cpp/PORTING.md). These functions are the only place that loosening is applied
// to the golden files.

#include <bit>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <vector>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>Splits a line at every occurrence of the separator.</summary>
    std::vector<std::string> Split(std::string_view text, char separator);

    /// <summary>Splits an option's name:rank:weight at its last two colons, or keeps it whole without them.</summary>
    std::vector<std::string> SplitOption(const std::string& field);

    /// <summary>Reads a whole field as a number, false when any of it is not part of one.</summary>
    template <typename TNumber>
    bool Parse(const std::string& field, TNumber& value)
    {
        const char* last = field.data() + field.size();
        std::from_chars_result result = std::from_chars(field.data(), last, value);

        return result.ec == std::errc() && result.ptr == last;
    }

    /// <summary>
    ///     True when both fields read back as the same number, bit for bit. The C# and the C++ need not write a
    ///     number with the same text, so a number is compared by its value. A number that is not finite is never
    ///     the same, so the line it sits on is reported.
    /// </summary>
    template <typename TNumber, typename TBits>
    bool SameNumber(const std::string& expected, const std::string& actual)
    {
        TNumber expectedValue{};
        TNumber actualValue{};

        return Parse(expected, expectedValue) && Parse(actual, actualValue) && std::isfinite(expectedValue) &&
               std::bit_cast<TBits>(expectedValue) == std::bit_cast<TBits>(actualValue);
    }

    /// <summary>True when both fields read back as the same float, bit for bit, and the expected one is finite.</summary>
    bool SameFloat(const std::string& expected, const std::string& actual);

    /// <summary>True when both fields read back as the same double, bit for bit, and the expected one is finite.</summary>
    bool SameDouble(const std::string& expected, const std::string& actual);

    /// <summary>True when both fields read back as the same whole number, a C# int or long.</summary>
    bool SameInteger(const std::string& expected, const std::string& actual);

    /// <summary>
    ///     True when two cycle lines agree: the text that is not a number is the same, and every number has the
    ///     same value. The cycle is an int and its length a double; the fields after it up to the first option are text;
    ///     each option's rank and weight are floats.
    /// </summary>
    /// <param name="firstOptionField">
    ///     The index of the first name:rank:weight field: 5 in the pilot's guard traces, 6 in the loaded traces, whose
    ///     observed column comes before the options.
    /// </param>
    bool SameLine(const std::string& expected, const std::string& actual, std::size_t firstOptionField = 5);

    /// <summary>
    ///     True when two lines of DecisionHistoryWriter's text agree, each number by value and the rest as text: a brain
    ///     line's cycle count, a reasoner line's three counts, a cycle line's index and record count as whole numbers, a
    ///     cycle line's roll and a record line's rank and weight as floats. A rank written none is text. Any other line,
    ///     the legend lines among them, is compared as text.
    /// </summary>
    bool SameHistoryLine(const std::string& expected, const std::string& actual);

    /// <summary>The kinds of field a header line of a loaded trace holds.</summary>
    enum class FieldKind
    {
        Text,
        Integer,
        Float,
    };

    /// <summary>
    ///     True when two tab-separated lines have as many fields as kinds are given, and agree field by field, each
    ///     compared as its kind says.
    /// </summary>
    bool SameFields(const std::string& expected, const std::string& actual, const std::vector<FieldKind>& kinds);
}
