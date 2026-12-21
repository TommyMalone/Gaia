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
    ///     Formats a float as .NET's value.ToString("G" + precision, CultureInfo.InvariantCulture) does: the given number
    ///     of significant digits, rounded half to even from the float's exact value, with trailing zeros dropped, a point
    ///     for the decimal mark, and E notation, as in 1E+09 and 9.99999975E-05, for an exponent of precision or more or
    ///     below -4. NaN, Infinity and -Infinity are written as .NET writes them, and negative zero as -0.
    /// </summary>
    /// <param name="value">The float to write.</param>
    /// <param name="precision">The number of significant digits, from 1 to 9.</param>
    std::string FormatGeneral(float value, int precision);
}
