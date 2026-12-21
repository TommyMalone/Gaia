#include "Helpers/RecordingWeightFunction.h"

namespace Gaia::Core::Tests::Helpers
{
    using Strings::AiString;
    using WeightFunctions::WeightValues;

    WeightValues RecordingWeightFunction::GetResult() const
    {
        return _result;
    }

    void RecordingWeightFunction::SetResult(WeightValues value)
    {
        _result = value;
    }

    float RecordingWeightFunction::GetLastFloat() const
    {
        return _lastFloat;
    }

    bool RecordingWeightFunction::GetLastBool() const
    {
        return _lastBool;
    }

    int RecordingWeightFunction::GetLastInt() const
    {
        return _lastInt;
    }

    AiString RecordingWeightFunction::GetLastString() const
    {
        return _lastString;
    }

    int RecordingWeightFunction::GetCalculationCount() const
    {
        return _calculationCount;
    }

    int RecordingWeightFunction::GetSelectCount() const
    {
        return _selectCount;
    }

    int RecordingWeightFunction::GetDeselectCount() const
    {
        return _deselectCount;
    }

    bool RecordingWeightFunction::OnInit([[maybe_unused]] Factories::AiCreationData& creationData)
    {
        // Built in code with its values set by hand, so a load is a spec mistake and is reported as one.
        return false;
    }

    WeightValues RecordingWeightFunction::CalculateBool(bool value)
    {
        SetLastBool(value);
        SetCalculationCount(GetCalculationCount() + 1);

        return GetResult();
    }

    WeightValues RecordingWeightFunction::CalculateInt(int value)
    {
        SetLastInt(value);
        SetCalculationCount(GetCalculationCount() + 1);

        return GetResult();
    }

    WeightValues RecordingWeightFunction::CalculateFloat(float value)
    {
        SetLastFloat(value);
        SetCalculationCount(GetCalculationCount() + 1);

        return GetResult();
    }

    WeightValues RecordingWeightFunction::CalculateString(AiString value)
    {
        SetLastString(value);
        SetCalculationCount(GetCalculationCount() + 1);

        return GetResult();
    }

    void RecordingWeightFunction::OnSelect()
    {
        SetSelectCount(GetSelectCount() + 1);
    }

    void RecordingWeightFunction::OnDeselect()
    {
        SetDeselectCount(GetDeselectCount() + 1);
    }
}

namespace Gaia::Core::Tests::Helpers
{
    void RecordingWeightFunction::SetLastFloat(float value)
    {
        _lastFloat = value;
    }

    void RecordingWeightFunction::SetLastBool(bool value)
    {
        _lastBool = value;
    }

    void RecordingWeightFunction::SetLastInt(int value)
    {
        _lastInt = value;
    }

    void RecordingWeightFunction::SetLastString(Strings::AiString value)
    {
        _lastString = value;
    }

    void RecordingWeightFunction::SetCalculationCount(int value)
    {
        _calculationCount = value;
    }

    void RecordingWeightFunction::SetSelectCount(int value)
    {
        _selectCount = value;
    }

    void RecordingWeightFunction::SetDeselectCount(int value)
    {
        _deselectCount = value;
    }

    std::string_view RecordingWeightFunction::GetTypeName() const
    {
        return "RecordingWeightFunction";
    }
}
