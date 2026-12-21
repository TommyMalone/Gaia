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
        float normalized = value == 0.0f ? 0.0f : value;
        std::uint32_t bits;
        std::memcpy(&bits, &normalized, sizeof(bits));

        return static_cast<int>(bits);
    }

    int GetHashCode(double value)
    {
        double normalized = value == 0.0 ? 0.0 : value;
        std::uint64_t bits;
        std::memcpy(&bits, &normalized, sizeof(bits));

        return static_cast<int>(static_cast<std::uint32_t>(bits) ^ static_cast<std::uint32_t>(bits >> 32));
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
}
