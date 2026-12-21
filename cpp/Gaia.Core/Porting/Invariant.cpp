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

    std::string FormatInvariantHex(int value, int digitCount)
    {
        constexpr char Digits[] = "0123456789ABCDEF";
        auto remaining = static_cast<unsigned int>(value);
        std::string text;

        do
        {
            text.insert(text.begin(), Digits[remaining % 16]);
            remaining /= 16;
        } while (remaining != 0);

        while (static_cast<int>(text.size()) < digitCount)
        {
            text.insert(text.begin(), '0');
        }

        return text;
    }
}
