#include "Helpers/RecordingGroupConsideration.h"

namespace Gaia::Core::Tests::Helpers
{
    using Considerations::ConsiderationBase;
    using WeightFunctions::WeightValues;

    RecordingGroupConsideration::RecordingGroupConsideration() = default;

    RecordingGroupConsideration::RecordingGroupConsideration(
        std::vector<std::unique_ptr<ConsiderationBase>> considerations)
        : GroupConsiderationBase(std::move(considerations))
    {
    }

    std::optional<WeightValues> RecordingGroupConsideration::GetAnswer() const
    {
        return _answer;
    }

    void RecordingGroupConsideration::SetAnswer(std::optional<WeightValues> value)
    {
        _answer = value;
    }

    bool RecordingGroupConsideration::GetGroupInitAnswer() const
    {
        return _groupInitAnswer;
    }

    void RecordingGroupConsideration::SetGroupInitAnswer(bool value)
    {
        _groupInitAnswer = value;
    }

    int RecordingGroupConsideration::GetCountAtGroupInit() const
    {
        return _countAtGroupInit;
    }

    float RecordingGroupConsideration::GetFirstAddendAtCombine() const
    {
        return _firstAddendAtCombine;
    }

    WeightValues RecordingGroupConsideration::GetTotalsAtCombine() const
    {
        return _totalsAtCombine;
    }

    float RecordingGroupConsideration::GetAddendSum() const
    {
        return _addendSum;
    }

    void RecordingGroupConsideration::SetCountAtGroupInit(int value)
    {
        _countAtGroupInit = value;
    }

    void RecordingGroupConsideration::SetFirstAddendAtCombine(float value)
    {
        _firstAddendAtCombine = value;
    }

    void RecordingGroupConsideration::SetTotalsAtCombine(WeightValues value)
    {
        _totalsAtCombine = value;
    }

    void RecordingGroupConsideration::SetAddendSum(float value)
    {
        _addendSum = value;
    }

    bool RecordingGroupConsideration::OnGroupInit([[maybe_unused]] Factories::AiCreationData& creationData)
    {
        SetCountAtGroupInit(static_cast<int>(GetConsiderations().size()));
        return GetGroupInitAnswer();
    }

    WeightValues RecordingGroupConsideration::CombineWeights()
    {
        if (GetConsiderations().size() > 0)
        {
            SetFirstAddendAtCombine(GetConsiderations()[0]->GetWeights().GetAddend());
        }

        SetTotalsAtCombine(GetTotals());

        for (std::size_t index = 0; index < GetConsiderations().size(); index++)
        {
            SetAddendSum(GetAddendSum() + GetConsiderations()[index]->GetWeights().GetAddend());
        }

        return GetAnswer().value_or(GetTotals());
    }

    std::string_view RecordingGroupConsideration::GetTypeName() const
    {
        return "RecordingGroupConsideration";
    }
}
