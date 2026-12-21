#include "Considerations/DistanceConsideration.h"

#include "Spatial/Vector3.h"

namespace Gaia::Core::Considerations
{
    using Spatial::Vector3;
    using Targets::TargetBase;
    using WeightFunctions::WeightFunctionBase;
    using WeightFunctions::WeightValues;

    DistanceConsideration::DistanceConsideration() = default;

    TargetBase* DistanceConsideration::GetFromTarget() const
    {
        return _fromTarget.get();
    }

    void DistanceConsideration::SetFromTarget(std::unique_ptr<TargetBase> value)
    {
        _fromTarget = std::move(value);
    }

    TargetBase* DistanceConsideration::GetToTarget() const
    {
        return _toTarget.get();
    }

    void DistanceConsideration::SetToTarget(std::unique_ptr<TargetBase> value)
    {
        _toTarget = std::move(value);
    }

    bool DistanceConsideration::GetIgnoreHeight() const
    {
        return _ignoreHeight;
    }

    void DistanceConsideration::SetIgnoreHeight(bool value)
    {
        _ignoreHeight = value;
    }

    WeightValues DistanceConsideration::GetMissingTargetWeights() const
    {
        return _missingTargetWeights;
    }

    void DistanceConsideration::SetMissingTargetWeights(WeightValues value)
    {
        _missingTargetWeights = value;
    }

    std::string_view DistanceConsideration::GetQueryPhrase() const
    {
        return "a float";
    }

    // Pending loading: OnInit.

    bool DistanceConsideration::CanConvert(WeightFunctionBase& weightFunction)
    {
        return weightFunction.ConvertsFloat();
    }

    WeightValues DistanceConsideration::CalculateWeights(WeightFunctionBase& weightFunction)
    {
        if (GetFromTarget() == nullptr || GetToTarget() == nullptr)
        {
            return GetMissingTargetWeights();
        }

        // Port only: the locals the C# declares inside the calls as out Vector3 from and out Vector3 to.
        Vector3 from;
        Vector3 to;

        if (!GetFromTarget()->TryGetPosition(from) || !GetToTarget()->TryGetPosition(to))
        {
            return GetMissingTargetWeights();
        }

        if (GetIgnoreHeight())
        {
            from = Vector3(from.GetX(), 0.0f, from.GetZ());
            to = Vector3(to.GetX(), 0.0f, to.GetZ());
        }

        return weightFunction.CalculateFloat(Vector3::Distance(from, to));
    }

    // Pending loading: TryLoadTarget.

    std::string_view DistanceConsideration::GetTypeName() const
    {
        return "DistanceConsideration";
    }
}
