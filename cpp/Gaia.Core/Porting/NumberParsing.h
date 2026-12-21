#pragma once

// Port only: this file has no C# twin. It is the one fixed substitute for the .NET calls that read a number from text
// in the invariant culture, float.TryParse and int.TryParse, and for string.Trim, over the UTF-8 text the C++ holds.

#include <string_view>

namespace Gaia::Core::Porting
{
    /// <summary>
    ///     float.TryParse(text, NumberStyles.Float, CultureInfo.InvariantCulture, out value), as .NET 10 reads it.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         Takes white space before and after the number (a space, a tab, a line feed, a vertical tab, a form feed or a
    ///         carriage return, and no other), one leading plus or minus sign, digits with at most one point among them and at
    ///         least one digit, and an exponent of e or E, an optional sign and digits. Nothing else: no digit grouping, no
    ///         hexadecimal, no sign after the number, no white space between the sign and the digits. Like .NET, it also takes
    ///         any run of NUL characters at the very end.
    ///     </para>
    ///     <para>
    ///         The value is the float nearest the decimal number, ties to even, however many digits the text has. A number
    ///         beyond the float range reads as an infinity and one too small as a zero of its sign, and both count as read.
    ///     </para>
    ///     <para>
    ///         Text that is not a number is compared, with all Unicode white space trimmed from both ends and its case
    ///         ignored, with Infinity, -Infinity, NaN, +Infinity, +NaN and -NaN. Each NaN reads as .NET's float.NaN, whose
    ///         bits are 0xFFC00000.
    ///     </para>
    /// </remarks>
    /// <returns>True when the text reads as a float. When it does not, value is 0, as .NET leaves its out parameter.</returns>
    bool TryParseInvariantFloat(std::string_view text, float& value);

    /// <summary>int.TryParse(text, NumberStyles.Integer, CultureInfo.InvariantCulture, out value), as .NET 10 reads it.</summary>
    /// <remarks>
    ///     Takes the same white space before and after the number as <see cref="TryParseInvariantFloat" />, one leading plus
    ///     or minus sign, and decimal digits, leading zeros included, and any run of NUL characters at the very end. A number
    ///     outside the int range is refused.
    /// </remarks>
    /// <returns>True when the text reads as an int. When it does not, value is 0, as .NET leaves its out parameter.</returns>
    bool TryParseInvariantInt(std::string_view text, int& value);

    /// <summary>
    ///     string.Trim(): the text without the white space at either end, where white space is every character
    ///     char.IsWhiteSpace calls white space, U+0009 to U+000D, U+0020, U+0085, U+00A0, U+1680, U+2000 to U+200A, U+2028,
    ///     U+2029, U+202F, U+205F and U+3000.
    /// </summary>
    /// <remarks>
    ///     The text is UTF-8. A malformed byte sequence reads as .NET's decoder reads it, as U+FFFD, which is not white
    ///     space, so trimming stops at it. The result is a view into the text.
    /// </remarks>
    std::string_view TrimWhiteSpace(std::string_view text);
}
