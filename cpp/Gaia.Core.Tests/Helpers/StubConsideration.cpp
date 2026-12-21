#include "Helpers/StubConsideration.h"

namespace Gaia::Core::Tests::Helpers
{
    using WeightFunctions::WeightValues;

    StubConsideration::StubConsideration(WeightValues weights)
    {
        SetWeights(weights);
    }

    void StubConsideration::Set(WeightValues weights)
    {
        SetWeights(weights);
    }

    void StubConsideration::Pass()
    {
        Set(WeightValues::Neutral);
    }

    void StubConsideration::Veto()
    {
        Set(WeightValues::Vetoed);
    }

    void StubConsideration::Calculate()
    {
    }
}
