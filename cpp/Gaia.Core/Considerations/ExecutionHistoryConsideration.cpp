#include "Considerations/ExecutionHistoryConsideration.h"

#include <string>

#include "Factories/AiCreationData.h"
#include "Factories/AttributeKind.h"
#include "Factories/ConceptualAbstraction.h"
#include "Factories/FactorySet.h"
#include "Options/OptionBase.h"
#include "Porting/Invariant.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Considerations
{
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Factories::SlotDescription;
    using Services::Time::ITimeSource;
    using Services::Time::Seconds;
    using WeightFunctions::WeightFunctionBase;
    using Specifications::SpecificationNode;
    using WeightFunctions::WeightValues;

    struct ExecutionHistoryConsideration::StaticFields
    {
        DescriptionBuilder Builder = DescriptionBuilder(
            ConceptualAbstraction::Considerations,
            "Weighs the option by whether it is running, has finished, has run before or has never run.");

        AttributeDescription RankRetentionFactorAttribute = Builder.Optional(
            "RankRetentionFactor", AttributeKind::Float, "0",
            "How much of the rank the option was selected at is kept while it runs, from 0 for none to 1 for all.");

        SlotDescription WhileRunningSlot = RoleSlot(Builder, "WhileRunning");
        SlotDescription FinishedSlot = RoleSlot(Builder, "Finished");
        SlotDescription NeverRunSlot = RoleSlot(Builder, "NeverRun");
        SlotDescription SinceLastRunSlot = RoleSlot(Builder, "SinceLastRun");

        ComponentDescription Description = Builder.Build();
    };

    const ExecutionHistoryConsideration::StaticFields& ExecutionHistoryConsideration::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& ExecutionHistoryConsideration::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& ExecutionHistoryConsideration::RankRetentionFactorAttribute()
    {
        return GetStaticFields().RankRetentionFactorAttribute;
    }

    const SlotDescription& ExecutionHistoryConsideration::WhileRunningSlot()
    {
        return GetStaticFields().WhileRunningSlot;
    }

    const SlotDescription& ExecutionHistoryConsideration::FinishedSlot()
    {
        return GetStaticFields().FinishedSlot;
    }

    const SlotDescription& ExecutionHistoryConsideration::NeverRunSlot()
    {
        return GetStaticFields().NeverRunSlot;
    }

    const SlotDescription& ExecutionHistoryConsideration::SinceLastRunSlot()
    {
        return GetStaticFields().SinceLastRunSlot;
    }

    const ComponentDescription& ExecutionHistoryConsideration::Description()
    {
        return GetStaticFields().Description;
    }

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

    bool ExecutionHistoryConsideration::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        SetTimeSource(creationData.GetTimeSource());

        if (node.HasAttribute(RankRetentionFactorAttribute().GetName()))
        {
            // Port only: the local the C# declares inside the call as out float rankRetentionFactor.
            float rankRetentionFactor = 0.0f;

            if (!node.ReadFloat(RankRetentionFactorAttribute().GetName(), rankRetentionFactor))
            {
                return false;
            }

            if (rankRetentionFactor < 0.0f || rankRetentionFactor > 1.0f)
            {
                // Port only: the local the C# declares inside the call as out string factorText.
                std::string factorText;
                node.TryGetString(RankRetentionFactorAttribute().GetName(), factorText);
                node.ReportMalformed(RankRetentionFactorAttribute().GetName(), factorText, "between 0 and 1");
                return false;
            }

            SetRankRetentionFactor(rankRetentionFactor);
        }

        // Every child is one of the four roles, since the factory refused anything else against the description.
        for (const std::shared_ptr<SpecificationNode>& child : node.GetChildren())
        {
            std::unique_ptr<WeightFunctionBase> weightFunction;

            if (child->GetName() == WhileRunningSlot().GetName())
            {
                if (!TryLoadRoleWeightFunction(*child, creationData, weightFunction))
                {
                    return false;
                }

                SetWhileRunningWeightFunction(std::move(weightFunction));
            }
            else if (child->GetName() == FinishedSlot().GetName())
            {
                if (!TryLoadRoleWeightFunction(*child, creationData, weightFunction))
                {
                    return false;
                }

                SetFinishedWeightFunction(std::move(weightFunction));
            }
            else if (child->GetName() == NeverRunSlot().GetName())
            {
                if (!TryLoadRoleWeightFunction(*child, creationData, weightFunction))
                {
                    return false;
                }

                SetNeverRunWeightFunction(std::move(weightFunction));
            }
            else if (child->GetName() == SinceLastRunSlot().GetName())
            {
                if (!TryLoadRoleWeightFunction(*child, creationData, weightFunction))
                {
                    return false;
                }

                SetSinceLastRunWeightFunction(std::move(weightFunction));
            }
        }

        return true;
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

    SlotDescription ExecutionHistoryConsideration::RoleSlot(DescriptionBuilder& builder, std::string_view spelling)
    {
        return builder.Slot(spelling, ConceptualAbstraction::WeightFunctions, 0, 1);
    }

    bool ExecutionHistoryConsideration::TryLoadRoleWeightFunction(
        SpecificationNode& roleNode,
        AiCreationData& creationData,
        std::unique_ptr<WeightFunctionBase>& weightFunction)
    {
        // Port: the child's creation data is a named local, since TryCreate takes it by reference.
        AiCreationData childData = creationData.ForChild(roleNode);

        if (!creationData.GetFactories().GetWeightFunctions().TryCreate(childData, weightFunction))
        {
            return false;
        }

        if (!weightFunction->ConvertsFloat())
        {
            creationData.ReportError("Line " + Porting::FormatInvariant(roleNode.GetLineNumber()) + ", the " +
                                     roleNode.GetNameSpelling() + " element's type " + roleNode.GetTypeSpelling() +
                                     " does not convert a float");
            weightFunction = nullptr;
            return false;
        }

        return true;
    }

    std::string_view ExecutionHistoryConsideration::GetTypeName() const
    {
        return "ExecutionHistoryConsideration";
    }
}
