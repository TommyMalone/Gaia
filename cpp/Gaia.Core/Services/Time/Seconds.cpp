#include "Services/Time/Seconds.h"

#include <cstdint>
#include <cstring>

#include "Porting/Invariant.h"

namespace Gaia::Core::Services::Time
{
    double Seconds::GetValue() const
    {
        return _value;
    }

    Seconds::Seconds() : _value(0.0)
    {
    }

    Seconds::Seconds(double value)
    {
        _value = value;
    }

    const Seconds Seconds::Zero = Seconds(0.0);

    Seconds operator+(Seconds left, Seconds right)
    {
        return Seconds(left.GetValue() + right.GetValue());
    }

    Seconds operator-(Seconds left, Seconds right)
    {
        return Seconds(left.GetValue() - right.GetValue());
    }

    bool operator<(Seconds left, Seconds right)
    {
        return left.GetValue() < right.GetValue();
    }

    bool operator>(Seconds left, Seconds right)
    {
        return left.GetValue() > right.GetValue();
    }

    bool operator<=(Seconds left, Seconds right)
    {
        return left.GetValue() <= right.GetValue();
    }

    bool operator>=(Seconds left, Seconds right)
    {
        return left.GetValue() >= right.GetValue();
    }

    bool Seconds::Equals(Seconds other) const
    {
        // Port only: double.Equals, which unlike == counts NaN equal to NaN, written out.
        return GetValue() == other.GetValue() || (GetValue() != GetValue() && other.GetValue() != other.GetValue());
    }

    int Seconds::GetHashCode() const
    {
        // Port only: double.GetHashCode, the low word XOR the high word of the bits, with 0 and -0 alike, written out.
        double value = GetValue() == 0.0 ? 0.0 : GetValue();
        std::uint64_t bits;
        std::memcpy(&bits, &value, sizeof(bits));

        return static_cast<int>(static_cast<std::uint32_t>(bits) ^ static_cast<std::uint32_t>(bits >> 32));
    }

    bool operator==(Seconds left, Seconds right)
    {
        return left.Equals(right);
    }

    bool operator!=(Seconds left, Seconds right)
    {
        return !left.Equals(right);
    }

    std::string Seconds::ToString() const
    {
        return Porting::FormatInvariant(GetValue()) + "s";
    }
}
