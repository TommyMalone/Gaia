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

    bool StubConsideration::OnInit([[maybe_unused]] Factories::AiCreationData& creationData)
    {
        // Built in code with its values set by hand, so a load is a spec mistake and is reported as one.
        return false;
    }

    void StubConsideration::Calculate()
    {
    }

    std::string_view StubConsideration::GetTypeName() const
    {
        return "StubConsideration";
    }
}
