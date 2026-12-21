// Port only: this file has no C# twin. See Numbers.h.

#include "Porting/Numbers.h"

#include <cmath>
#include <cstdint>
#include <cstring>

namespace Gaia::Core::Porting
{
    bool Equals(float left, float right)
    {
        return left == right || (left != left && right != right);
    }

    bool Equals(double left, double right)
    {
        return left == right || (left != left && right != right);
    }

    int GetHashCode(float value)
    {
        std::uint32_t bits;
        std::memcpy(&bits, &value, sizeof(bits));

        // .NET's own test, Single.GetHashCode in System.Private.CoreLib: every NaN and both zeros keep only the bits
        // of the exponent, so values that Equals calls equal hash alike.
        if (((bits - 1u) & 0x7FFFFFFFu) >= 0x7F800000u)
        {
            bits &= 0x7F800000u;
        }

        return static_cast<int>(bits);
    }

    int GetHashCode(double value)
    {
        std::uint64_t bits;
        std::memcpy(&bits, &value, sizeof(bits));

        // .NET's own test, Double.GetHashCode, as for a float above.
        if (((bits - 1u) & 0x7FFFFFFFFFFFFFFFu) >= 0x7FF0000000000000u)
        {
            bits &= 0x7FF0000000000000u;
        }

        return static_cast<int>(static_cast<std::uint32_t>(bits) ^ static_cast<std::uint32_t>(bits >> 32));
    }

    int SaturatingToInt(float value)
    {
        // .NET 9 and later convert a float to an int by saturating: NaN gives 0, and a value beyond the range gives
        // the nearer bound. A plain cast is undefined for those values in C++.
        if (std::isnan(value))
        {
            return 0;
        }

        if (value >= 2147483648.0f)
        {
            return 2147483647;
        }

        if (value < -2147483648.0f)
        {
            return -2147483647 - 1;
        }

        return static_cast<int>(value);
    }

    int CombineHashCodes(int first, int second)
    {
        std::uint32_t combined = static_cast<std::uint32_t>(first);
        combined ^= static_cast<std::uint32_t>(second) + 0x9E3779B9u + (combined << 6) + (combined >> 2);

        return static_cast<int>(combined);
    }
}

namespace Gaia::Core::Porting
{
    float Max(float first, float second)
    {
        // The order of the tests is .NET's own, MathF.Max in System.Private.CoreLib.
        if (first != second)
        {
            if (!std::isnan(first))
            {
                return second < first ? first : second;
            }

            return first;
        }

        return std::signbit(second) ? first : second;
    }

    float Min(float first, float second)
    {
        // The order of the tests is .NET's own, MathF.Min in System.Private.CoreLib.
        if (first != second)
        {
            if (!std::isnan(first))
            {
                return first < second ? first : second;
            }

            return first;
        }

        return std::signbit(first) ? first : second;
    }

    float Abs(float value)
    {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &value, sizeof(bits));
        bits &= 0x7FFFFFFFu;
        float result = 0.0f;
        std::memcpy(&result, &bits, sizeof(result));
        return result;
    }
}
