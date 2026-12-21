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
}
