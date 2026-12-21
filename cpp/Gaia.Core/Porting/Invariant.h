#pragma once

// Port only: this file has no C# twin. It is the one fixed substitute for FormattableString.Invariant and for the
// invariant formatting C# string interpolation gives a number.

#include <string>

namespace Gaia::Core::Porting
{
    /// <summary>
    ///     Formats a float as .NET formats one invariantly: the shortest text that reads back as the same float, a
    ///     point for the decimal mark, and E notation, as in 1E+15 and 1E-05, for an exponent of 9 or more or below -4.
    /// </summary>
    std::string FormatInvariant(float value);

    /// <summary>Formats a double the same way, with E notation for an exponent of 17 or more or below -4.</summary>
    std::string FormatInvariant(double value);

    /// <summary>Formats an int as decimal digits with a leading minus for a negative value.</summary>
    std::string FormatInvariant(int value);
}
