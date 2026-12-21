#include "WeightFunctions/StringWeightFunction.h"

#include "Porting/Dictionary.h"

namespace Gaia::Core::WeightFunctions
{
    using Strings::AiString;

    // Pending loading: EntryBuilder.

    // Pending loading: TextAttribute.

    // Pending loading: Builder.

    // Pending loading: EntrySlot.

    // Pending loading: DefaultSlot.

    // Pending loading: Description.

    StringWeightFunction::StringWeightFunction() : StringWeightFunction(WeightValues::Neutral)
    {
    }

    StringWeightFunction::StringWeightFunction(WeightValues defaultWeights)
    {
        SetDefaultWeights(defaultWeights);
    }

    WeightValues StringWeightFunction::GetDefaultWeights() const
    {
        return _defaultWeights;
    }

    void StringWeightFunction::SetDefaultWeights(WeightValues value)
    {
        _defaultWeights = value;
    }

    bool StringWeightFunction::ConvertsString() const
    {
        return true;
    }

    void StringWeightFunction::AddEntry(AiString value, WeightValues weights)
    {
        _entries[value] = weights;
    }

    // Pending loading: OnInit.

    WeightValues StringWeightFunction::CalculateString(AiString value)
    {
        // Port only: the local the C# declares inside the call as out WeightValues weights.
        WeightValues weights;

        return Porting::TryGetValue(_entries, value, weights) ? weights : GetDefaultWeights();
    }

    std::string_view StringWeightFunction::GetTypeName() const
    {
        return "StringWeightFunction";
    }
}
