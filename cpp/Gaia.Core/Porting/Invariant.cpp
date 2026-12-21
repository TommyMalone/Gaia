// Port only: this file has no C# twin. See Invariant.h.

#include "Porting/Invariant.h"

#include <charconv>
#include <system_error>

namespace Gaia::Core::Porting
{
    std::string FormatInvariant(float value)
    {
        char buffer[64];
        std::to_chars_result result = std::to_chars(buffer, buffer + sizeof(buffer), value);

        return std::string(buffer, result.ptr);
    }

    std::string FormatInvariant(double value)
    {
        char buffer[64];
        std::to_chars_result result = std::to_chars(buffer, buffer + sizeof(buffer), value);

        return std::string(buffer, result.ptr);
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
