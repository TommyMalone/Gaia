#include "WeightFunctions/FloatSequenceWeightFunction.h"

#include <utility>

#include "Porting/GaiaAssert.h"
#include "Porting/Invariant.h"

namespace Gaia::Core::WeightFunctions
{
    FloatSequenceWeightFunction::FloatSequenceWeightFunction() : FloatSequenceWeightFunction(WeightValues::Neutral)
    {
    }

    FloatSequenceWeightFunction::FloatSequenceWeightFunction(WeightValues defaultWeights)
    {
        SetDefaultWeights(defaultWeights);
    }

    WeightValues FloatSequenceWeightFunction::GetDefaultWeights() const
    {
        return _defaultWeights;
    }

    void FloatSequenceWeightFunction::SetDefaultWeights(WeightValues value)
    {
        _defaultWeights = value;
    }

    Services::Random::IRandomSource& FloatSequenceWeightFunction::GetRandomSource() const
    {
        return *_randomSource;
    }

    void FloatSequenceWeightFunction::SetRandomSource(Services::Random::IRandomSource& value)
    {
        _randomSource = &value;
    }

    bool FloatSequenceWeightFunction::ConvertsFloat() const
    {
        return true;
    }

    void FloatSequenceWeightFunction::AddEntry(std::unique_ptr<FloatSequenceEntry> entry)
    {
        // Port only: C# fails on a null entry with a NullReferenceException. The C++ asserts, and refuses the
        // null once the assert is compiled out, rather than dereference it.
        if (entry == nullptr)
        {
            GAIA_ASSERT(entry != nullptr, "A null entry cannot be added.");
            return;
        }

        if (_entries.size() > 0)
        {
            FloatSequenceEntry& previousEntry = *_entries[_entries.size() - 1];

            if (entry->GetThresholdMin() < previousEntry.GetThresholdMax())
            {
                GAIA_ASSERT(entry->GetThresholdMin() >= previousEntry.GetThresholdMax(),
                            "A float sequence entry starting at " + Porting::FormatInvariant(entry->GetThresholdMin()) +
                                " cannot follow one reaching " +
                                Porting::FormatInvariant(previousEntry.GetThresholdMax()) +
                                ". Entries must be added in ascending order and must not overlap.");
                // Port only: the safe outcome once the assert is compiled out, the entry refused and freed, as the C#
                // leaves the function unchanged when it throws.
                return;
            }
        }

        _entries.push_back(std::move(entry));
        _entries.back()->RollThreshold(GetRandomSource());
    }

    WeightValues FloatSequenceWeightFunction::CalculateFloat(float value)
    {
        for (const std::unique_ptr<FloatSequenceEntry>& entry : _entries)
        {
            if (value <= entry->GetThreshold())
            {
                return entry->GetWeights();
            }
        }

        return GetDefaultWeights();
    }

    void FloatSequenceWeightFunction::OnSelect()
    {
        for (const std::unique_ptr<FloatSequenceEntry>& entry : _entries)
        {
            if (entry->GetRerollOnSelect())
            {
                entry->RollThreshold(GetRandomSource());
            }
        }
    }

    std::string_view FloatSequenceWeightFunction::GetTypeName() const
    {
        return "FloatSequenceWeightFunction";
    }
}
