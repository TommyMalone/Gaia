#pragma once

// Port only: this file has no C# twin. It is the one fixed substitute for the character classes of
// System.Xml.XmlConvert, which work on UTF-16 code units, and for the test of whether UTF-8 text is well formed, which
// XML text must be and a C# string, holding code units rather than bytes, always is but for a lone surrogate.

#include <cstddef>
#include <string_view>

namespace Gaia::Core::Porting
{
    /// <summary>
    ///     XmlConvert.IsStartNCNameChar: whether the code unit may open a name with no colon. .NET 10 answers from the
    ///     letters of XML 1.0's fourth edition (Appendix B, Letter and the underscore), and so does this.
    /// </summary>
    bool IsStartNCNameChar(char16_t character);

    /// <summary>
    ///     XmlConvert.IsNCNameChar: whether the code unit may stand in a name with no colon after its first, the
    ///     fourth edition's NameChar without the colon.
    /// </summary>
    bool IsNCNameChar(char16_t character);

    /// <summary>
    ///     XmlConvert.IsXmlChar: whether the code unit is a character XML carries as itself, U+0009, U+000A, U+000D,
    ///     U+0020 to U+D7FF and U+E000 to U+FFFD. A surrogate is not, since XML carries one only as half of a pair.
    /// </summary>
    bool IsXmlChar(char16_t character);

    /// <summary>
    ///     XmlConvert.IsXmlSurrogatePair: whether the two code units are a high surrogate followed by a low one. The
    ///     low half comes first among the arguments, as in .NET.
    /// </summary>
    bool IsXmlSurrogatePair(char16_t lowChar, char16_t highChar);

    /// <summary>
    ///     Whether the text is well-formed UTF-8: each sequence the shortest for its character, no surrogate encoded on
    ///     its own, nothing above U+10FFFF and no sequence cut short.
    /// </summary>
    /// <returns>The offset of the first byte of the first ill-formed sequence, or the text's length when there is none.</returns>
    std::size_t FindIllFormedUtf8(std::string_view text);
}
