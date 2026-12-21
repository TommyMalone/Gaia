// Port only: this file has no C# twin. See Utf16.h.

#include "Porting/Utf16.h"

#include <algorithm>
#include <iterator>

#include "Porting/CaseTables.h"

namespace Gaia::Core::Porting
{
    namespace
    {
        /// <summary>What the table maps the code to, or the code itself where the table does not hold it.</summary>
        template <typename TPair, std::size_t Count, typename TCode>
        TCode Map(const TPair (&pairs)[Count], TCode code)
        {
            const TPair* found = std::lower_bound(std::begin(pairs), std::end(pairs), code,
                                                  [](const TPair& pair, TCode value) { return pair.From < value; });

            return found != std::end(pairs) && found->From == code ? found->To : code;
        }

        bool IsHighSurrogate(char16_t unit)
        {
            return unit >= 0xD800 && unit <= 0xDBFF;
        }
    }

    Utf16Reader::Utf16Reader(std::string_view text) : _text(text)
    {
    }

    bool Utf16Reader::MoveNext()
    {
        if (_pendingLowSurrogate != 0)
        {
            _current = _pendingLowSurrogate;
            _pendingLowSurrogate = 0;
            return true;
        }

        if (_index >= _text.size())
        {
            return false;
        }

        unsigned char lead = static_cast<unsigned char>(_text[_index]);
        char32_t codePoint = 0xFFFD;
        std::size_t length = 1;
        std::size_t continuation = 0;

        // The well-formed byte sequences of the Unicode Standard, Table 3-7: the lead byte sets how many continuation
        // bytes follow, and the range the first of them may take, which rules out overlong forms, surrogates and code
        // points above U+10FFFF.
        unsigned char firstLow = 0x80;
        unsigned char firstHigh = 0xBF;

        if (lead < 0x80)
        {
            codePoint = lead;
        }
        else if (lead >= 0xC2 && lead <= 0xDF)
        {
            codePoint = lead & 0x1Fu;
            continuation = 1;
        }
        else if (lead >= 0xE0 && lead <= 0xEF)
        {
            codePoint = lead & 0x0Fu;
            continuation = 2;
            firstLow = lead == 0xE0 ? 0xA0 : 0x80;
            firstHigh = lead == 0xED ? 0x9F : 0xBF;
        }
        else if (lead >= 0xF0 && lead <= 0xF4)
        {
            codePoint = lead & 0x07u;
            continuation = 3;
            firstLow = lead == 0xF0 ? 0x90 : 0x80;
            firstHigh = lead == 0xF4 ? 0x8F : 0xBF;
        }

        if (continuation > 0)
        {
            // Read continuation bytes while they are in range. A sequence cut short is one maximal ill-formed subpart,
            // which .NET's decoder replaces with a single U+FFFD, consuming the lead and every byte read so far.
            std::size_t read = 0;

            while (read < continuation && _index + 1 + read < _text.size())
            {
                unsigned char next = static_cast<unsigned char>(_text[_index + 1 + read]);
                unsigned char low = read == 0 ? firstLow : static_cast<unsigned char>(0x80);
                unsigned char high = read == 0 ? firstHigh : static_cast<unsigned char>(0xBF);

                if (next < low || next > high)
                {
                    break;
                }

                codePoint = (codePoint << 6) | (next & 0x3Fu);
                read++;
            }

            length = 1 + read;

            if (read < continuation)
            {
                codePoint = 0xFFFD;
            }
        }

        _index += length;

        if (codePoint >= 0x10000)
        {
            char32_t offsetCodePoint = codePoint - 0x10000;
            _current = static_cast<char16_t>(0xD800 + (offsetCodePoint >> 10));
            _pendingLowSurrogate = static_cast<char16_t>(0xDC00 + (offsetCodePoint & 0x3FF));
        }
        else
        {
            _current = static_cast<char16_t>(codePoint);
        }

        return true;
    }

    char16_t Utf16Reader::GetCurrent() const
    {
        return _current;
    }

    char16_t ToLowerInvariant(char16_t character)
    {
        if (character < 0x80)
        {
            return character >= u'A' && character <= u'Z' ? static_cast<char16_t>(character + (u'a' - u'A')) : character;
        }

        return Map(CaseTables::LowerInvariant, character);
    }

    bool EqualsOrdinalIgnoreCase(std::string_view left, std::string_view right)
    {
        Utf16Reader leftReader(left);
        Utf16Reader rightReader(right);

        while (true)
        {
            bool hasLeft = leftReader.MoveNext();
            bool hasRight = rightReader.MoveNext();

            if (hasLeft != hasRight)
            {
                return false;
            }

            if (!hasLeft)
            {
                return true;
            }

            char16_t leftUnit = leftReader.GetCurrent();
            char16_t rightUnit = rightReader.GetCurrent();

            // .NET compares a surrogate pair by its code point only where both texts hold one at the same place. The
            // reader hands a low surrogate over after every high one, and never one alone.
            if (IsHighSurrogate(leftUnit) && IsHighSurrogate(rightUnit))
            {
                leftReader.MoveNext();
                rightReader.MoveNext();
                char32_t leftScalar = 0x10000 + ((static_cast<char32_t>(leftUnit) - 0xD800) << 10) +
                                      (static_cast<char32_t>(leftReader.GetCurrent()) - 0xDC00);
                char32_t rightScalar = 0x10000 + ((static_cast<char32_t>(rightUnit) - 0xD800) << 10) +
                                       (static_cast<char32_t>(rightReader.GetCurrent()) - 0xDC00);

                if (Map(CaseTables::OrdinalUpperSupplementary, leftScalar) !=
                    Map(CaseTables::OrdinalUpperSupplementary, rightScalar))
                {
                    return false;
                }

                continue;
            }

            if (leftUnit != rightUnit &&
                Map(CaseTables::OrdinalUpper, leftUnit) != Map(CaseTables::OrdinalUpper, rightUnit))
            {
                return false;
            }
        }
    }
}
