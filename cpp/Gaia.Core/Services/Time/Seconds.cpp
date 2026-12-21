#include "Services/Time/Seconds.h"

#include "Porting/Invariant.h"
#include "Porting/Numbers.h"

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
        return Porting::Equals(GetValue(), other.GetValue());
    }

    int Seconds::GetHashCode() const
    {
        return Porting::GetHashCode(GetValue());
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
