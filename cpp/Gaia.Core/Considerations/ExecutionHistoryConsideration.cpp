#include "Considerations/ExecutionHistoryConsideration.h"

#include "Options/OptionBase.h"

namespace Gaia::Core::Considerations
{
    using Services::Time::ITimeSource;
    using Services::Time::Seconds;
    using WeightFunctions::WeightFunctionBase;
    using WeightFunctions::WeightValues;

    ExecutionHistoryConsideration::ExecutionHistoryConsideration() = default;

    ITimeSource& ExecutionHistoryConsideration::GetTimeSource() const
    {
        return *_timeSource;
    }

    void ExecutionHistoryConsideration::SetTimeSource(ITimeSource& value)
    {
        _timeSource = &value;
    }

    float ExecutionHistoryConsideration::GetRankWhenLastSelected() const
    {
        return _rankWhenLastSelected;
    }

    void ExecutionHistoryConsideration::SetRankWhenLastSelected(float value)
    {
        _rankWhenLastSelected = value;
    }

    float ExecutionHistoryConsideration::GetRankRetentionFactor() const
    {
        return _rankRetentionFactor;
    }

    void ExecutionHistoryConsideration::SetRankRetentionFactor(float value)
    {
        _rankRetentionFactor = value;
    }

    WeightFunctionBase* ExecutionHistoryConsideration::GetWhileRunningWeightFunction() const
    {
        return _whileRunningWeightFunction.get();
    }

    void ExecutionHistoryConsideration::SetWhileRunningWeightFunction(std::unique_ptr<WeightFunctionBase> value)
    {
        _whileRunningWeightFunction = std::move(value);
    }

    WeightFunctionBase* ExecutionHistoryConsideration::GetFinishedWeightFunction() const
    {
        return _finishedWeightFunction.get();
    }

    void ExecutionHistoryConsideration::SetFinishedWeightFunction(std::unique_ptr<WeightFunctionBase> value)
    {
        _finishedWeightFunction = std::move(value);
    }

    WeightFunctionBase* ExecutionHistoryConsideration::GetNeverRunWeightFunction() const
    {
        return _neverRunWeightFunction.get();
    }

    void ExecutionHistoryConsideration::SetNeverRunWeightFunction(std::unique_ptr<WeightFunctionBase> value)
    {
        _neverRunWeightFunction = std::move(value);
    }

    WeightFunctionBase* ExecutionHistoryConsideration::GetSinceLastRunWeightFunction() const
    {
        return _sinceLastRunWeightFunction.get();
    }

    void ExecutionHistoryConsideration::SetSinceLastRunWeightFunction(std::unique_ptr<WeightFunctionBase> value)
    {
        _sinceLastRunWeightFunction = std::move(value);
    }

    void ExecutionHistoryConsideration::Calculate()
    {
        if (IsSelected())
        {
            Seconds timeSinceSelected = GetTimeSource().GetCurrentTime() - _selectedTime;

            SetWeights(GetFinishedWeightFunction() != nullptr && GetOption() != nullptr && GetOption()->IsDone()
                           ? Convert(GetFinishedWeightFunction(), timeSinceSelected)
                           : RetainRank(Convert(GetWhileRunningWeightFunction(), timeSinceSelected)));
        }
        else if (!_hasRun)
        {
            // Nothing has elapsed that a weight function could read, so this case is normally a constant.
            SetWeights(Convert(GetNeverRunWeightFunction(), Seconds::Zero));
        }
        else
        {
            SetWeights(Convert(GetSinceLastRunWeightFunction(), GetTimeSource().GetCurrentTime() - _deselectedTime));
        }
    }

    void ExecutionHistoryConsideration::OnSelect()
    {
        _selectedTime = GetTimeSource().GetCurrentTime();

        // Option.Calculate ran this cycle, so Option.Rank is the one it was selected at.
        SetRankWhenLastSelected(GetOption() != nullptr ? GetOption()->GetRank() : WeightValues::NoRank);

        // Any of the four can be a FloatSequenceWeightFunction, which rolls fresh thresholds on Select, so
        // selection reaches all of them.
        if (GetWhileRunningWeightFunction() != nullptr)
        {
            GetWhileRunningWeightFunction()->Select();
        }

        if (GetFinishedWeightFunction() != nullptr)
        {
            GetFinishedWeightFunction()->Select();
        }

        if (GetNeverRunWeightFunction() != nullptr)
        {
            GetNeverRunWeightFunction()->Select();
        }

        if (GetSinceLastRunWeightFunction() != nullptr)
        {
            GetSinceLastRunWeightFunction()->Select();
        }
    }

    void ExecutionHistoryConsideration::OnDeselect()
    {
        _deselectedTime = GetTimeSource().GetCurrentTime();
        _hasRun = true;

        if (GetWhileRunningWeightFunction() != nullptr)
        {
            GetWhileRunningWeightFunction()->Deselect();
        }

        if (GetFinishedWeightFunction() != nullptr)
        {
            GetFinishedWeightFunction()->Deselect();
        }

        if (GetNeverRunWeightFunction() != nullptr)
        {
            GetNeverRunWeightFunction()->Deselect();
        }

        if (GetSinceLastRunWeightFunction() != nullptr)
        {
            GetSinceLastRunWeightFunction()->Deselect();
        }
    }

    WeightValues ExecutionHistoryConsideration::RetainRank(WeightValues weights)
    {
        if (GetRankRetentionFactor() <= 0.0f || GetRankWhenLastSelected() <= 0.0f)
        {
            return weights;
        }

        float retainedRank = GetRankWhenLastSelected() * GetRankRetentionFactor();

        if (retainedRank <= weights.GetRank())
        {
            return weights;
        }

        return WeightValues(weights.GetAddend(), weights.GetMultiplier(), retainedRank);
    }

    WeightValues ExecutionHistoryConsideration::Convert(WeightFunctionBase* weightFunction, Seconds elapsedTime)
    {
        // Weight functions convert floats. Considerations measure elapsed times on scales of seconds to minutes,
        // which sit far inside float precision, so the narrowing loses nothing a curve could see.
        return weightFunction != nullptr ? weightFunction->CalculateFloat(static_cast<float>(elapsedTime.GetValue()))
                                         : WeightValues::Neutral;
    }

    std::string_view ExecutionHistoryConsideration::GetTypeName() const
    {
        return "ExecutionHistoryConsideration";
    }
}
