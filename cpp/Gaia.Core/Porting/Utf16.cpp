// Port only: this file has no C# twin. See Utf16.h.

#include "Porting/Utf16.h"

namespace Gaia::Core::Porting
{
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
        char32_t minimum = 0;

        if (lead < 0x80)
        {
            codePoint = lead;
        }
        else if ((lead & 0xE0) == 0xC0)
        {
            codePoint = lead & 0x1Fu;
            continuation = 1;
            minimum = 0x80;
        }
        else if ((lead & 0xF0) == 0xE0)
        {
            codePoint = lead & 0x0Fu;
            continuation = 2;
            minimum = 0x800;
        }
        else if ((lead & 0xF8) == 0xF0)
        {
            codePoint = lead & 0x07u;
            continuation = 3;
            minimum = 0x10000;
        }

        if (continuation > 0)
        {
            bool isWellFormed = true;

            for (std::size_t offset = 1; offset <= continuation; offset++)
            {
                if (_index + offset >= _text.size())
                {
                    isWellFormed = false;
                    break;
                }

                unsigned char next = static_cast<unsigned char>(_text[_index + offset]);

                if ((next & 0xC0) != 0x80)
                {
                    isWellFormed = false;
                    break;
                }

                codePoint = (codePoint << 6) | (next & 0x3Fu);
            }

            if (isWellFormed && codePoint >= minimum && codePoint <= 0x10FFFF &&
                (codePoint < 0xD800 || codePoint > 0xDFFF))
            {
                length = continuation + 1;
            }
            else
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
        if (character >= u'A' && character <= u'Z')
        {
            return static_cast<char16_t>(character + (u'a' - u'A'));
        }

        if (character >= 0x00C0 && character <= 0x00DE && character != 0x00D7)
        {
            return static_cast<char16_t>(character + 0x20);
        }

        return character;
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

            if (ToLowerInvariant(leftReader.GetCurrent()) != ToLowerInvariant(rightReader.GetCurrent()))
            {
                return false;
            }
        }
    }
}
