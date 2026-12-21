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
    ///     Lowers one UTF-16 code unit as char.ToLowerInvariant does, for A to Z and the capitals of the Latin-1
    ///     Supplement, U+00C0 to U+00DE without U+00D7. Every other code unit comes back unchanged, which differs from .NET
    ///     for capitals beyond Latin-1.
    /// </summary>
    char16_t ToLowerInvariant(char16_t character);

    /// <summary>
    ///     Compares two texts code unit by code unit after lowering each with ToLowerInvariant, which is what
    ///     StringComparison.OrdinalIgnoreCase does within the range ToLowerInvariant covers.
    /// </summary>
    bool EqualsOrdinalIgnoreCase(std::string_view left, std::string_view right);
}
