#include "WeightFunctions/CurveWeightFunction.h"

#include <utility>

namespace Gaia::Core::WeightFunctions
{
    using Curves::Curve;

    CurveWeightFunction::CurveWeightFunction() = default;

    Curve* CurveWeightFunction::GetAddendCurve() const
    {
        return _addendCurve.get();
    }

    void CurveWeightFunction::SetAddendCurve(std::unique_ptr<Curve> value)
    {
        _addendCurve = std::move(value);
    }

    Curve* CurveWeightFunction::GetMultiplierCurve() const
    {
        return _multiplierCurve.get();
    }

    void CurveWeightFunction::SetMultiplierCurve(std::unique_ptr<Curve> value)
    {
        _multiplierCurve = std::move(value);
    }

    float CurveWeightFunction::GetRank() const
    {
        return _rank;
    }

    void CurveWeightFunction::SetRank(float value)
    {
        _rank = value;
    }

    bool CurveWeightFunction::ConvertsFloat() const
    {
        return true;
    }

    // Pending loading: OnInit.

    WeightValues CurveWeightFunction::CalculateFloat(float value)
    {
        float addend = GetAddendCurve() != nullptr ? GetAddendCurve()->Evaluate(value) : 0.0f;
        float multiplier = GetMultiplierCurve() != nullptr ? GetMultiplierCurve()->Evaluate(value) : 1.0f;

        // A negative multiplier would flip the option's weight rather than discourage it, so the curve's output
        // clamps at the veto.
        if (multiplier < 0.0f)
        {
            multiplier = 0.0f;
        }

        return WeightValues(addend, multiplier, GetRank());
    }

    // Pending loading: WarnAboutNegativeKeyframes.

    // Pending loading: TryLoadCurve.

    std::string_view CurveWeightFunction::GetTypeName() const
    {
        return "CurveWeightFunction";
    }
}
