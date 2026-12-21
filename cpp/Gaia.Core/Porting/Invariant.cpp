// Port only: this file has no C# twin. See Invariant.h.

#include "Porting/Invariant.h"

#include <charconv>
#include <cmath>
#include <cstdlib>
#include <system_error>

namespace Gaia::Core::Porting
{
    namespace
    {
        /// <summary>
        ///     Lays out the shortest round-trip digits that std::to_chars gives in scientific form the way .NET does.
        ///     .NET picks fixed notation while the decimal exponent is at least -5 and below the type's precision, 9 for a
        ///     float and 17 for a double, and E notation with a signed exponent of at least two digits otherwise.
        /// </summary>
        std::string FormatShortest(const char* first, const char* last, int precision)
        {
            std::string scientific(first, last);

            if (scientific == "inf" || scientific == "-inf" || scientific == "nan" || scientific == "-nan")
            {
                if (scientific == "inf")
                {
                    return "Infinity";
                }

                if (scientific == "-inf")
                {
                    return "-Infinity";
                }

                return "NaN";
            }

            std::string sign;
            std::size_t position = 0;

            if (scientific[position] == '-')
            {
                sign = "-";
                position++;
            }

            std::size_t exponentMark = scientific.find('e');
            std::string mantissa = scientific.substr(position, exponentMark - position);
            int exponent = std::atoi(scientific.c_str() + exponentMark + 1);

            std::string digits;

            for (char character : mantissa)
            {
                if (character != '.')
                {
                    digits += character;
                }
            }

            if (digits == "0")
            {
                return sign + "0";
            }

            int digitCount = static_cast<int>(digits.size());

            if (exponent >= -5 && exponent < precision)
            {
                std::string text;

                if (exponent < 0)
                {
                    text = "0." + std::string(static_cast<std::size_t>(-exponent - 1), '0') + digits;
                }
                else if (exponent + 1 >= digitCount)
                {
                    text = digits + std::string(static_cast<std::size_t>(exponent + 1 - digitCount), '0');
                }
                else
                {
                    text = digits.substr(0, static_cast<std::size_t>(exponent + 1)) + "." +
                           digits.substr(static_cast<std::size_t>(exponent + 1));
                }

                return sign + text;
            }

            std::string text = digits.substr(0, 1);

            if (digitCount > 1)
            {
                text += "." + digits.substr(1);
            }

            int exponentSize = std::abs(exponent);
            std::string exponentText = std::to_string(exponentSize);

            if (exponentText.size() < 2)
            {
                exponentText = "0" + exponentText;
            }

            return sign + text + (exponent < 0 ? "E-" : "E+") + exponentText;
        }
    }

    std::string FormatInvariant(float value)
    {
        char buffer[64];
        std::to_chars_result result = std::to_chars(buffer, buffer + sizeof(buffer), value, std::chars_format::scientific);

        return FormatShortest(buffer, result.ptr, 9);
    }

    std::string FormatInvariant(double value)
    {
        char buffer[64];
        std::to_chars_result result = std::to_chars(buffer, buffer + sizeof(buffer), value, std::chars_format::scientific);

        return FormatShortest(buffer, result.ptr, 17);
    }

    std::string FormatInvariant(int value)
    {
        return std::to_string(value);
    }

    std::string FormatInvariant(long long value)
    {
        return std::to_string(value);
    }

    std::string FormatGeneral(float value, int precision)
    {
        if (std::isnan(value))
        {
            return "NaN";
        }

        if (std::isinf(value))
        {
            return value < 0.0f ? "-Infinity" : "Infinity";
        }

        // std::to_chars rounds the float's exact value to the digits asked for, half to even, as .NET's formatting does.
        char buffer[64];
        std::to_chars_result result =
            std::to_chars(buffer, buffer + sizeof(buffer), value, std::chars_format::scientific, precision - 1);
        std::string scientific(buffer, result.ptr);

        std::string sign;
        std::size_t position = 0;

        if (scientific[position] == '-')
        {
            sign = "-";
            position++;
        }

        std::size_t exponentMark = scientific.find('e');
        int exponent = std::atoi(scientific.c_str() + exponentMark + 1);

        std::string digits;

        for (std::size_t index = position; index < exponentMark; index++)
        {
            if (scientific[index] != '.')
            {
                digits += scientific[index];
            }
        }

        while (digits.size() > 1 && digits.back() == '0')
        {
            digits.pop_back();
        }

        if (digits == "0")
        {
            return sign + "0";
        }

        int digitCount = static_cast<int>(digits.size());

        if (exponent > -5 && exponent < precision)
        {
            std::string text;

            if (exponent < 0)
            {
                text = "0." + std::string(static_cast<std::size_t>(-exponent - 1), '0') + digits;
            }
            else if (exponent + 1 >= digitCount)
            {
                text = digits + std::string(static_cast<std::size_t>(exponent + 1 - digitCount), '0');
            }
            else
            {
                text = digits.substr(0, static_cast<std::size_t>(exponent + 1)) + "." +
                       digits.substr(static_cast<std::size_t>(exponent + 1));
            }

            return sign + text;
        }

        std::string text = digits.substr(0, 1);

        if (digitCount > 1)
        {
            text += "." + digits.substr(1);
        }

        std::string exponentText = std::to_string(std::abs(exponent));

        if (exponentText.size() < 2)
        {
            exponentText = "0" + exponentText;
        }

        return sign + text + (exponent < 0 ? "E-" : "E+") + exponentText;
    }
}
