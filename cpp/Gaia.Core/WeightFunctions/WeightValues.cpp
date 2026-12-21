#include "WeightFunctions/WeightValues.h"

#include "Porting/Invariant.h"
#include "Porting/Numbers.h"

namespace Gaia::Core::WeightFunctions
{
    float WeightValues::GetAddend() const
    {
        return _addend;
    }

    float WeightValues::GetMultiplier() const
    {
        return _multiplier;
    }

    float WeightValues::GetRank() const
    {
        return _rank;
    }

    WeightValues::WeightValues() : _addend(0.0f), _multiplier(0.0f), _rank(0.0f)
    {
    }

    WeightValues::WeightValues(float addend, float multiplier, float rank)
    {
        _addend = addend;
        _multiplier = multiplier;
        _rank = rank;
    }

    const WeightValues WeightValues::Neutral = WeightValues(0.0f, 1.0f, NoRank);

    const WeightValues WeightValues::Vetoed = WeightValues(0.0f, 0.0f, NoRank);

    bool WeightValues::Equals(WeightValues other) const
    {
        return Porting::Equals(GetAddend(), other.GetAddend()) &&
               Porting::Equals(GetMultiplier(), other.GetMultiplier()) && Porting::Equals(GetRank(), other.GetRank());
    }

    int WeightValues::GetHashCode() const
    {
        return Porting::CombineHashCodes(
            Porting::CombineHashCodes(Porting::GetHashCode(GetAddend()), Porting::GetHashCode(GetMultiplier())),
            Porting::GetHashCode(GetRank()));
    }

    bool operator==(WeightValues left, WeightValues right)
    {
        return left.Equals(right);
    }

    bool operator!=(WeightValues left, WeightValues right)
    {
        return !left.Equals(right);
    }

    std::string WeightValues::ToString() const
    {
        return "Addend " + Porting::FormatInvariant(GetAddend()) + ", Multiplier " +
               Porting::FormatInvariant(GetMultiplier()) + ", Rank " + Porting::FormatInvariant(GetRank());
    }
}
