// Port only: this file has no C# twin. See NumberParsing.h.

#include "Porting/NumberParsing.h"

#include <bit>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <system_error>

#include "Porting/Utf16.h"

namespace Gaia::Core::Porting
{
    namespace
    {
        /// <summary>.NET's float.NaN, which has the sign bit set, unlike std::numeric_limits&lt;float&gt;::quiet_NaN.</summary>
        constexpr std::uint32_t DotNetFloatNaNBits = 0xFFC00000u;

        /// <summary>
        ///     The white space .NET's number parser takes before and after a number, its IsWhite: a space, or U+0009 to
        ///     U+000D. NumberStyles.AllowLeadingWhite and AllowTrailingWhite mean only these.
        /// </summary>
        bool IsNumberWhite(char character)
        {
            return character == ' ' || (character >= '\t' && character <= '\r');
        }

        bool IsDigit(char character)
        {
            return character >= '0' && character <= '9';
        }

        /// <summary>
        ///     Steps past the NUL characters at the end of a number, which .NET takes for compatibility (its TrailingZeros),
        ///     and answers whether that reaches the end of the text.
        /// </summary>
        bool OnlyNulCharactersRemain(std::string_view text, std::size_t index)
        {
            while (index < text.size() && text[index] == '\0')
            {
                index++;
            }

            return index == text.size();
        }

        /// <summary>Whether the bytes are exactly the UTF-8 of one character char.IsWhiteSpace calls white space.</summary>
        bool IsWhiteSpaceSequence(std::string_view sequence)
        {
            switch (sequence.size())
            {
            case 1:
                return IsNumberWhite(sequence[0]);
            case 2:
                // U+0085 and U+00A0.
                return sequence[0] == '\xC2' && (sequence[1] == '\x85' || sequence[1] == '\xA0');
            case 3:
            {
                unsigned char second = static_cast<unsigned char>(sequence[1]);
                unsigned char third = static_cast<unsigned char>(sequence[2]);

                switch (static_cast<unsigned char>(sequence[0]))
                {
                case 0xE1:
                    // U+1680.
                    return second == 0x9A && third == 0x80;
                case 0xE2:
                    // U+2000 to U+200A, U+2028, U+2029 and U+202F, then U+205F.
                    return (second == 0x80 && ((third >= 0x80 && third <= 0x8A) || third == 0xA8 || third == 0xA9 ||
                                               third == 0xAF)) ||
                           (second == 0x81 && third == 0x9F);
                case 0xE3:
                    // U+3000.
                    return second == 0x80 && third == 0x80;
                default:
                    return false;
                }
            }
            default:
                return false;
            }
        }

        /// <summary>
        ///     Reads the text as .NET's number parser reads a number under NumberStyles.Float, without the infinity and NaN
        ///     symbols, and leaves the float in value.
        /// </summary>
        /// <returns>False when the text is not a number in that form.</returns>
        bool TryParseFloatNumber(std::string_view text, float& value)
        {
            std::size_t index = 0;

            while (index < text.size() && IsNumberWhite(text[index]))
            {
                index++;
            }

            // The invariant culture's negative pattern puts no space between the sign and the digits, so white space
            // after the sign ends the number there, with no digits read.
            bool isNegative = false;

            if (index < text.size() && (text[index] == '+' || text[index] == '-'))
            {
                isNegative = text[index] == '-';
                index++;
            }

            // The decimal exponent of the first digit that is not zero, as .NET's NumberBuffer.Scale counts it: the
            // number is 0.d1d2d3... times ten to this power.
            std::int64_t scale = 0;
            bool hasDigits = false;
            bool hasNonZeroDigit = false;
            bool hasPoint = false;
            std::size_t numberStart = index;

            while (index < text.size())
            {
                char character = text[index];

                if (IsDigit(character))
                {
                    hasDigits = true;

                    if (character != '0' || hasNonZeroDigit)
                    {
                        hasNonZeroDigit = true;

                        if (!hasPoint)
                        {
                            scale++;
                        }
                    }
                    else if (hasPoint)
                    {
                        scale--;
                    }
                }
                else if (character == '.' && !hasPoint)
                {
                    hasPoint = true;
                }
                else
                {
                    break;
                }

                index++;
            }

            if (!hasDigits)
            {
                return false;
            }

            // An exponent is e or E, an optional sign and at least one digit. Without a digit the e is not part of the
            // number, and the text fails at it below. .NET's Number.TryParseNumber, at an exponent digit that finds the
            // exponent already at 100000000 or more, sets the exponent to int.MaxValue and the mantissa's scale to 0, and
            // skips the digits left. This instead stops adding digits there and keeps the mantissa's scale. Through
            // from_chars both give the same float, an infinity or a signed zero, for any text whose mantissa has fewer
            // than about 10^8 digits.
            if (index < text.size() && (text[index] == 'e' || text[index] == 'E'))
            {
                std::size_t exponentIndex = index + 1;
                bool isExponentNegative = false;

                if (exponentIndex < text.size() && (text[exponentIndex] == '+' || text[exponentIndex] == '-'))
                {
                    isExponentNegative = text[exponentIndex] == '-';
                    exponentIndex++;
                }

                if (exponentIndex < text.size() && IsDigit(text[exponentIndex]))
                {
                    std::int64_t exponent = 0;

                    while (exponentIndex < text.size() && IsDigit(text[exponentIndex]))
                    {
                        if (exponent < 100000000)
                        {
                            exponent = exponent * 10 + (text[exponentIndex] - '0');
                        }

                        exponentIndex++;
                    }

                    scale += isExponentNegative ? -exponent : exponent;
                    index = exponentIndex;
                }
            }

            std::size_t numberEnd = index;

            while (index < text.size() && IsNumberWhite(text[index]))
            {
                index++;
            }

            if (!OnlyNulCharactersRemain(text, index))
            {
                return false;
            }

            float magnitude = 0.0f;

            if (hasNonZeroDigit)
            {
                // std::from_chars takes the digits, the point and the exponent as they stand, without the sign, and rounds
                // to the nearest float, ties to even, as .NET does, however many digits there are. It answers out of range
                // only for a number that rounds to zero or past the largest float, which .NET reads as a zero or an
                // infinity; the scale tells which.
                std::from_chars_result result =
                    std::from_chars(text.data() + numberStart, text.data() + numberEnd, magnitude, std::chars_format::general);

                if (result.ec == std::errc::result_out_of_range)
                {
                    magnitude = scale > 0 ? std::numeric_limits<float>::infinity() : 0.0f;
                }
                else if (result.ec != std::errc() || result.ptr != text.data() + numberEnd)
                {
                    return false;
                }
            }

            value = isNegative ? -magnitude : magnitude;
            return true;
        }
    }

    bool TryParseInvariantFloat(std::string_view text, float& value)
    {
        value = 0.0f;

        if (TryParseFloatNumber(text, value))
        {
            return true;
        }

        value = 0.0f;

        // .NET then trims the text with string.Trim, which takes all Unicode white space, and compares what is left
        // with the invariant culture's symbols, ignoring case, in this order.
        std::string_view trimmed = TrimWhiteSpace(text);
        float nan = std::bit_cast<float>(DotNetFloatNaNBits);

        if (EqualsOrdinalIgnoreCase(trimmed, "Infinity"))
        {
            value = std::numeric_limits<float>::infinity();
            return true;
        }

        if (EqualsOrdinalIgnoreCase(trimmed, "-Infinity"))
        {
            value = -std::numeric_limits<float>::infinity();
            return true;
        }

        if (EqualsOrdinalIgnoreCase(trimmed, "NaN"))
        {
            value = nan;
            return true;
        }

        if (!trimmed.empty() && trimmed[0] == '+')
        {
            trimmed.remove_prefix(1);

            if (EqualsOrdinalIgnoreCase(trimmed, "Infinity"))
            {
                value = std::numeric_limits<float>::infinity();
                return true;
            }

            if (EqualsOrdinalIgnoreCase(trimmed, "NaN"))
            {
                value = nan;
                return true;
            }

            return false;
        }

        if (!trimmed.empty() && trimmed[0] == '-' && EqualsOrdinalIgnoreCase(trimmed.substr(1), "NaN"))
        {
            value = nan;
            return true;
        }

        return false;
    }

    bool TryParseInvariantInt(std::string_view text, int& value)
    {
        value = 0;

        std::size_t index = 0;

        while (index < text.size() && IsNumberWhite(text[index]))
        {
            index++;
        }

        bool isNegative = false;

        if (index < text.size() && (text[index] == '+' || text[index] == '-'))
        {
            isNegative = text[index] == '-';
            index++;
        }

        if (index >= text.size() || !IsDigit(text[index]))
        {
            return false;
        }

        while (index < text.size() && text[index] == '0')
        {
            index++;
        }

        std::size_t significantStart = index;

        while (index < text.size() && IsDigit(text[index]))
        {
            index++;
        }

        std::size_t significantEnd = index;

        while (index < text.size() && IsNumberWhite(text[index]))
        {
            index++;
        }

        if (!OnlyNulCharactersRemain(text, index))
        {
            return false;
        }

        // More than ten digits after the leading zeros is past the int range whatever they are.
        if (significantEnd - significantStart > 10)
        {
            return false;
        }

        std::int64_t magnitude = 0;

        if (significantEnd > significantStart)
        {
            std::from_chars_result result =
                std::from_chars(text.data() + significantStart, text.data() + significantEnd, magnitude);

            if (result.ec != std::errc())
            {
                return false;
            }
        }

        std::int64_t signedValue = isNegative ? -magnitude : magnitude;

        if (signedValue < (std::numeric_limits<int>::min)() || signedValue > (std::numeric_limits<int>::max)())
        {
            return false;
        }

        value = static_cast<int>(signedValue);
        return true;
    }

    std::string_view TrimWhiteSpace(std::string_view text)
    {
        // Every white space character is one to three bytes of well-formed UTF-8 whose first byte cannot continue
        // another character, so a match at either end is a whole character .NET would decode there.
        bool trimmed = true;

        while (trimmed)
        {
            trimmed = false;

            for (std::size_t length = 1; length <= 3 && length <= text.size(); length++)
            {
                if (IsWhiteSpaceSequence(text.substr(0, length)))
                {
                    text.remove_prefix(length);
                    trimmed = true;
                    break;
                }
            }
        }

        trimmed = true;

        while (trimmed)
        {
            trimmed = false;

            for (std::size_t length = 1; length <= 3 && length <= text.size(); length++)
            {
                if (IsWhiteSpaceSequence(text.substr(text.size() - length)))
                {
                    text.remove_suffix(length);
                    trimmed = true;
                    break;
                }
            }
        }

        return text;
    }
}
