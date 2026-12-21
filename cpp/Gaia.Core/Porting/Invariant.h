#pragma once

// Port only: this file has no C# twin. It is the one fixed substitute for FormattableString.Invariant and for the
// invariant formatting C# string interpolation gives a number.

#include <string>

namespace Gaia::Core::Porting
{
    /// <summary>
    ///     Formats a float as std::to_chars does with no format given: the shortest text that reads back as the same
    ///     float, with a point for the decimal mark. The text need not match what .NET writes for the same float.
    /// </summary>
    std::string FormatInvariant(float value);

    /// <summary>Formats a double the same way.</summary>
    std::string FormatInvariant(double value);

    /// <summary>Formats an int as decimal digits with a leading minus for a negative value.</summary>
    std::string FormatInvariant(int value);

    /// <summary>Formats a long the same way, as decimal digits with a leading minus for a negative value.</summary>
    std::string FormatInvariant(long long value);

    /// <summary>
    ///     The format "X" followed by a count of digits, as value.ToString("X4") gives it for an int that is not
    ///     negative: upper-case hexadecimal digits, with zeros in front up to the count. A count of 1 is the format "X".
    /// </summary>
    /// <remarks>
    ///     This is the one hexadecimal format the library prints, the number of a UTF-16 code unit in a report, and it is
    ///     not loosened by the rule on number text, which is about floats and doubles: the values check compares it with .NET
    ///     for every code unit.
    /// </remarks>
    std::string FormatInvariantHex(int value, int digitCount);
}
