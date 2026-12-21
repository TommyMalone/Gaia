#pragma once

// Port only: this file has no C# twin. The C# hashes and compares the UTF-16 code units of a string, and the C++
// holds names as UTF-8, so these give the C++ the same code units to work on, without allocating.

#include <cstddef>
#include <string_view>

namespace Gaia::Core::Porting
{
    /// <summary>
    ///     Walks UTF-8 text as the UTF-16 code units C# would hold for it, one at a time. Each maximal ill-formed
    ///     subpart reads as one U+FFFD, as .NET's decoder reads it, and a character beyond U+FFFF as its two surrogates.
    /// </summary>
    class Utf16Reader
    {
    public:
        /// <summary>Creates a reader at the start of the text.</summary>
        explicit Utf16Reader(std::string_view text);

        /// <summary>Moves to the next code unit.</summary>
        /// <returns>True while a code unit is left to read.</returns>
        bool MoveNext();

        /// <summary>The code unit the reader has reached.</summary>
        char16_t GetCurrent() const;

    private:
        std::string_view _text;
        std::size_t _index = 0;
        char16_t _current = 0;

        /// <summary>The low surrogate still owed after a character beyond U+FFFF, or 0 when none is.</summary>
        char16_t _pendingLowSurrogate = 0;
    };

    /// <summary>
    ///     Lowers one UTF-16 code unit as char.ToLowerInvariant does, by the simple lower case mapping, from the table
    ///     Porting/CaseTables.h holds. A surrogate comes back unchanged, as in .NET, so text lowered code unit by code unit
    ///     keeps a character beyond U+FFFF as it is.
    /// </summary>
    char16_t ToLowerInvariant(char16_t character);

    /// <summary>
    ///     Compares two texts as string.Equals with StringComparison.OrdinalIgnoreCase does: code unit by code unit, each by
    ///     its simple upper case mapping as .NET's ordinal casing has it, which keeps U+0131 and U+017F as they are, and a
    ///     surrogate pair that stands at the same place in both texts by the upper case of its code point.
    /// </summary>
    bool EqualsOrdinalIgnoreCase(std::string_view left, std::string_view right);
}
