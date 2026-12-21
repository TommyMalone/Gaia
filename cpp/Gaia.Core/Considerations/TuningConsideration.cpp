#include "Considerations/TuningConsideration.h"

namespace Gaia::Core::Considerations
{
    using WeightFunctions::WeightValues;

    constinit const WeightValues TuningConsideration::Default(1.0f, 1.0f, WeightValues::NoRank);

    TuningConsideration::TuningConsideration() : TuningConsideration(Default)
    {
    }

    TuningConsideration::TuningConsideration(WeightValues weights)
    {
        SetWeights(weights);
    }

    void TuningConsideration::Calculate()
    {
    }

    const TuningConsideration* TuningConsideration::AsTuningConsideration() const
    {
        return this;
    }

    std::string_view TuningConsideration::GetTypeName() const
    {
        return "TuningConsideration";
    }
}
