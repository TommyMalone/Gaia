#include "Helpers/StubWeightedConsideration.h"

namespace Gaia::Core::Tests::Helpers
{
    using WeightFunctions::WeightFunctionBase;
    using WeightFunctions::WeightValues;

    float StubWeightedConsideration::GetQueryResult() const
    {
        return _queryResult;
    }

    void StubWeightedConsideration::SetQueryResult(float value)
    {
        _queryResult = value;
    }

    int StubWeightedConsideration::GetCalculateWeightsCount() const
    {
        return _calculateWeightsCount;
    }

    void StubWeightedConsideration::SetCalculateWeightsCount(int value)
    {
        _calculateWeightsCount = value;
    }

    std::string_view StubWeightedConsideration::GetQueryPhrase() const
    {
        return "a float";
    }

    bool StubWeightedConsideration::OnInit([[maybe_unused]] Factories::AiCreationData& creationData)
    {
        // Built in code with its values set by hand, so a load is a spec mistake and is reported as one.
        return false;
    }

    bool StubWeightedConsideration::CanConvert(WeightFunctionBase& weightFunction)
    {
        return weightFunction.ConvertsFloat();
    }

    WeightValues StubWeightedConsideration::CalculateWeights(WeightFunctionBase& weightFunction)
    {
        SetCalculateWeightsCount(GetCalculateWeightsCount() + 1);

        return weightFunction.CalculateFloat(GetQueryResult());
    }

    std::string_view StubWeightedConsideration::GetTypeName() const
    {
        return "StubWeightedConsideration";
    }
}
