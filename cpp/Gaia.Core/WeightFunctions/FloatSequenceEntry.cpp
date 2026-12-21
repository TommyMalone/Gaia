#include "WeightFunctions/FloatSequenceEntry.h"

#include "Porting/GaiaAssert.h"
#include "Porting/Invariant.h"

namespace Gaia::Core::WeightFunctions
{
    FloatSequenceEntry::FloatSequenceEntry(float threshold, WeightValues weights)
        : FloatSequenceEntry(threshold, threshold, weights)
    {
    }

    FloatSequenceEntry::FloatSequenceEntry(float thresholdMin, float thresholdMax, WeightValues weights)
    {
        if (thresholdMax < thresholdMin)
        {
            GAIA_ASSERT(thresholdMax >= thresholdMin,
                        "A float sequence entry cannot roll between " + Porting::FormatInvariant(thresholdMin) +
                            " and " + Porting::FormatInvariant(thresholdMax) +
                            ", since the maximum is below the minimum.");
            // Port only: the safe value once the assert is compiled out, an entry fixed at the minimum, which C# never
            // makes because it throws.
            thresholdMax = thresholdMin;
        }

        SetThresholdMin(thresholdMin);
        SetThresholdMax(thresholdMax);
        SetWeights(weights);

        SetThreshold(thresholdMin);
    }

    float FloatSequenceEntry::GetThresholdMin() const
    {
        return _thresholdMin;
    }

    void FloatSequenceEntry::SetThresholdMin(float value)
    {
        _thresholdMin = value;
    }

    float FloatSequenceEntry::GetThresholdMax() const
    {
        return _thresholdMax;
    }

    void FloatSequenceEntry::SetThresholdMax(float value)
    {
        _thresholdMax = value;
    }

    WeightValues FloatSequenceEntry::GetWeights() const
    {
        return _weights;
    }

    void FloatSequenceEntry::SetWeights(WeightValues value)
    {
        _weights = value;
    }

    float FloatSequenceEntry::GetThreshold() const
    {
        return _threshold;
    }

    void FloatSequenceEntry::SetThreshold(float value)
    {
        _threshold = value;
    }

    bool FloatSequenceEntry::GetRerollOnSelect() const
    {
        return _rerollOnSelect;
    }

    void FloatSequenceEntry::SetRerollOnSelect(bool value)
    {
        _rerollOnSelect = value;
    }

    bool FloatSequenceEntry::IsRandomized() const
    {
        return GetThresholdMax() > GetThresholdMin();
    }

    void FloatSequenceEntry::RollThreshold(Services::Random::IRandomSource& randomSource)
    {
        if (!IsRandomized())
        {
            return;
        }

        SetThreshold(GetThresholdMin() + randomSource.NextFloat() * (GetThresholdMax() - GetThresholdMin()));
    }
}
