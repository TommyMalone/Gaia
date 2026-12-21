#include "Curves/CurveKeyframe.h"

namespace Gaia::Core::Curves
{
    float CurveKeyframe::GetInput() const
    {
        return _input;
    }

    float CurveKeyframe::GetValue() const
    {
        return _value;
    }

    float CurveKeyframe::GetInTangent() const
    {
        return _inTangent;
    }

    float CurveKeyframe::GetOutTangent() const
    {
        return _outTangent;
    }

    CurveKeyframe::CurveKeyframe() : _input(0.0f), _value(0.0f), _inTangent(0.0f), _outTangent(0.0f)
    {
    }

    CurveKeyframe::CurveKeyframe(float input, float value) : CurveKeyframe(input, value, 0.0f, 0.0f)
    {
    }

    CurveKeyframe::CurveKeyframe(float input, float value, float inTangent, float outTangent)
    {
        _input = input;
        _value = value;
        _inTangent = inTangent;
        _outTangent = outTangent;
    }

    CurveKeyframe CurveKeyframe::WithTangents(float inTangent, float outTangent) const
    {
        return CurveKeyframe(GetInput(), GetValue(), inTangent, outTangent);
    }
}
