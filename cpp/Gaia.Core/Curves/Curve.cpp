#include "Curves/Curve.h"

#include <cstddef>
#include <string>

#include "Porting/GaiaAssert.h"
#include "Porting/Invariant.h"

namespace Gaia::Core::Curves
{
    Curve::Curve() = default;

    const std::vector<CurveKeyframe>& Curve::GetKeyframes() const
    {
        return _keyframes;
    }

    void Curve::AddKeyframe(CurveKeyframe keyframe)
    {
        int index = IndexAtOrAfter(keyframe.GetInput());

        // IndexAtOrAfter stops at the keyframe holding this input when there is one, so this index is the only
        // place a keyframe at the same input can be.
        if (index < static_cast<int>(_keyframes.size()) &&
            _keyframes[static_cast<std::size_t>(index)].GetInput() == keyframe.GetInput())
        {
            GAIA_ASSERT(_keyframes[static_cast<std::size_t>(index)].GetInput() != keyframe.GetInput(),
                        "A curve already holds a keyframe at input " +
                            Porting::FormatInvariant(keyframe.GetInput()) + ". A curve holds one keyframe per input.");
            // Port only: the safe value once the assert is compiled out, the curve left as it was, as C# leaves it
            // when it throws.
            return;
        }

        _keyframes.insert(_keyframes.begin() + index, keyframe);
    }

    bool Curve::SetKeyframe(CurveKeyframe keyframe)
    {
        int index = IndexAtOrAfter(keyframe.GetInput());

        if (index == static_cast<int>(_keyframes.size()) ||
            _keyframes[static_cast<std::size_t>(index)].GetInput() != keyframe.GetInput())
        {
            return false;
        }

        _keyframes[static_cast<std::size_t>(index)] = keyframe;
        return true;
    }

    bool Curve::RemoveKeyframe(float input)
    {
        int index = IndexAtOrAfter(input);

        if (index == static_cast<int>(_keyframes.size()) ||
            _keyframes[static_cast<std::size_t>(index)].GetInput() != input)
        {
            return false;
        }

        if (static_cast<int>(_keyframes.size()) == 1)
        {
            GAIA_ASSERT(static_cast<int>(_keyframes.size()) != 1,
                        "A curve keeps its only keyframe, the one at input " + Porting::FormatInvariant(input) +
                            ". An empty curve reports 0 for every input.");
            // Port only: the safe value once the assert is compiled out, the curve left as it was and false, since
            // nothing was removed. C# throws instead.
            return false;
        }

        _keyframes.erase(_keyframes.begin() + index);
        return true;
    }

    void Curve::SetLinearTangents()
    {
        for (int index = 0; index < static_cast<int>(_keyframes.size()); index++)
        {
            float inTangent = index > 0 ? LinearSlopeBetween(index - 1, index) : 0.0f;
            float outTangent =
                index < static_cast<int>(_keyframes.size()) - 1 ? LinearSlopeBetween(index, index + 1) : 0.0f;

            _keyframes[static_cast<std::size_t>(index)] =
                _keyframes[static_cast<std::size_t>(index)].WithTangents(inTangent, outTangent);
        }
    }

    float Curve::Evaluate(float input) const
    {
        if (static_cast<int>(_keyframes.size()) == 0)
        {
            return 0.0f;
        }

        if (input <= _keyframes[0].GetInput())
        {
            return _keyframes[0].GetValue();
        }

        CurveKeyframe last = _keyframes[static_cast<std::size_t>(static_cast<int>(_keyframes.size()) - 1)];

        if (input >= last.GetInput())
        {
            return last.GetValue();
        }

        int segment = 0;

        // Port only: C#'s list indexer throws an ArgumentOutOfRangeException when the search reads past the last
        // keyframe, which only a curve of one keyframe reaches, when the input or that keyframe's input is NaN and
        // neither clamp above holds. The C++ asserts, and gives the only keyframe's value rather than read past it.
        if (segment + 1 >= static_cast<int>(_keyframes.size()))
        {
            GAIA_ASSERT(segment + 1 < static_cast<int>(_keyframes.size()),
                        "Index was out of range. Must be non-negative and less than the size of the collection.");
            return last.GetValue();
        }

        while (_keyframes[static_cast<std::size_t>(segment + 1)].GetInput() < input)
        {
            segment++;
        }

        return EvaluateSegment(segment, input);
    }

    int Curve::IndexAtOrAfter(float input) const
    {
        int index = 0;

        while (index < static_cast<int>(_keyframes.size()) &&
               _keyframes[static_cast<std::size_t>(index)].GetInput() < input)
        {
            index++;
        }

        return index;
    }

    float Curve::LinearSlopeBetween(int firstIndex, int secondIndex) const
    {
        return (_keyframes[static_cast<std::size_t>(secondIndex)].GetValue() -
                _keyframes[static_cast<std::size_t>(firstIndex)].GetValue()) /
               (_keyframes[static_cast<std::size_t>(secondIndex)].GetInput() -
                _keyframes[static_cast<std::size_t>(firstIndex)].GetInput());
    }

    float Curve::EvaluateSegment(int segment, float input) const
    {
        CurveKeyframe start = _keyframes[static_cast<std::size_t>(segment)];
        CurveKeyframe end = _keyframes[static_cast<std::size_t>(segment + 1)];

        float inputSpan = end.GetInput() - start.GetInput();
        float position = (input - start.GetInput()) / inputSpan;
        float positionSquared = position * position;
        float positionCubed = positionSquared * position;

        // The four cubic Hermite basis functions, weighting the values and tangents at each end of the segment. See
        // the reference on Curve. The tangents are multiplied by inputSpan below because they are slopes per unit
        // of input, and position runs from 0 to 1 across the segment however wide the segment is.
        float startValueWeight = 2.0f * positionCubed - 3.0f * positionSquared + 1.0f;
        float startTangentWeight = positionCubed - 2.0f * positionSquared + position;
        float endValueWeight = -2.0f * positionCubed + 3.0f * positionSquared;
        float endTangentWeight = positionCubed - positionSquared;

        return startValueWeight * start.GetValue() + startTangentWeight * inputSpan * start.GetOutTangent() +
               endValueWeight * end.GetValue() + endTangentWeight * inputSpan * end.GetInTangent();
    }
}
