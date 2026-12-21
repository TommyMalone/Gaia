#include "Considerations/GroupConsideration.h"

#include <string>

#include "Considerations/TuningConsideration.h"
#include "Factories/AiCreationData.h"
#include "Factories/ConceptualAbstraction.h"
#include "Porting/Invariant.h"
#include "Porting/Numbers.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Considerations
{
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Specifications::SpecificationNode;
    using WeightFunctions::WeightValues;

    struct GroupConsideration::StaticFields
    {
        // Port: the builder is moved out of the chain, since it is never copied.
        DescriptionBuilder Builder = std::move(
            DescriptionBuilder(ConceptualAbstraction::Considerations,
                               "Groups considerations and reports their combined values as one.")
                .Add(ConsiderationSlot()));

        AttributeDescription BooleanOperatorAttribute = Builder.Enumeration<BooleanOperator>(
            "BooleanOperator", ToString(BooleanOperator::And),
            "Which held considerations must allow the option, And for all of them, Or for at least one, and Not, which "
            "holds one, for that one vetoing it.");

        AttributeDescription RankOperatorAttribute =
            // In the C#, a Stryker directive stands here, turning off the swap of this member for a LINQ call, which
            // does not compile inside nameof. Stryker does not run on the C++.
            Builder.Enumeration<RankOperator>(
                "RankOperator", ToString(RankOperator::Max),
                "How the held considerations' ranks combine, Max for the highest, Min for the lowest, Sum for their "
                "total.");

        ComponentDescription Description = Builder.Build();
    };

    const GroupConsideration::StaticFields& GroupConsideration::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& GroupConsideration::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& GroupConsideration::BooleanOperatorAttribute()
    {
        return GetStaticFields().BooleanOperatorAttribute;
    }

    const AttributeDescription& GroupConsideration::RankOperatorAttribute()
    {
        return GetStaticFields().RankOperatorAttribute;
    }

    const ComponentDescription& GroupConsideration::Description()
    {
        return GetStaticFields().Description;
    }

    GroupConsideration::GroupConsideration() = default;

    GroupConsideration::GroupConsideration(std::vector<std::unique_ptr<ConsiderationBase>> considerations)
        : GroupConsiderationBase(std::move(considerations))
    {
    }

    BooleanOperator GroupConsideration::GetBooleanOperator() const
    {
        return _booleanOperator;
    }

    void GroupConsideration::SetBooleanOperator(BooleanOperator value)
    {
        _booleanOperator = value;
    }

    RankOperator GroupConsideration::GetRankOperator() const
    {
        return _rankOperator;
    }

    void GroupConsideration::SetRankOperator(RankOperator value)
    {
        _rankOperator = value;
    }

    bool GroupConsideration::OnGroupInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        BooleanOperator booleanOperator = GetBooleanOperator();

        if (node.HasAttribute(BooleanOperatorAttribute().GetName()) &&
            !node.ReadEnumeration(BooleanOperatorAttribute().GetName(), booleanOperator))
        {
            return false;
        }

        SetBooleanOperator(booleanOperator);

        RankOperator rankOperator = GetRankOperator();

        if (node.HasAttribute(RankOperatorAttribute().GetName()) &&
            !node.ReadEnumeration(RankOperatorAttribute().GetName(), rankOperator))
        {
            return false;
        }

        SetRankOperator(rankOperator);

        if (GetBooleanOperator() == BooleanOperator::Not && GetConsiderations().size() != 1)
        {
            ReportNotHoldingOtherThanOne(creationData);
            return false;
        }

        WarnWhenATuningFixesTheAnswer(creationData);
        return true;
    }

    WeightValues GroupConsideration::CombineWeights()
    {
        if (GetBooleanOperator() == BooleanOperator::And && GetRankOperator() == RankOperator::Max)
        {
            return GetTotals();
        }

        const std::vector<std::unique_ptr<ConsiderationBase>>& held = GetConsiderations();
        bool leavesOutVetoes = GetBooleanOperator() == BooleanOperator::Or && AnyAllows(held);

        float addend = 0.0f;
        float multiplier = leavesOutVetoes ? 0.0f : 1.0f;
        float rank = WeightValues::NoRank;
        bool hasRank = false;

        for (std::size_t index = 0; index < held.size(); index++)
        {
            WeightValues weights = held[index]->GetWeights();

            if (leavesOutVetoes && weights.GetMultiplier() <= 0.0f)
            {
                continue;
            }

            addend += weights.GetAddend();
            multiplier = leavesOutVetoes
                             ? Porting::Max(multiplier, weights.GetMultiplier())
                             : multiplier * weights.GetMultiplier();

            if (weights.GetRank() != WeightValues::NoRank)
            {
                rank = hasRank ? CombineRanks(rank, weights.GetRank()) : weights.GetRank();
                hasRank = true;
            }
        }

        if (GetBooleanOperator() == BooleanOperator::Not)
        {
            multiplier = multiplier > 0.0f ? 0.0f : 1.0f;
        }

        return WeightValues(addend, multiplier, rank);
    }

    bool GroupConsideration::AnyAllows(const std::vector<std::unique_ptr<ConsiderationBase>>& held)
    {
        for (std::size_t index = 0; index < held.size(); index++)
        {
            if (held[index]->GetWeights().GetMultiplier() > 0.0f)
            {
                return true;
            }
        }

        return false;
    }

    float GroupConsideration::CombineRanks(float combined, float rank) const
    {
        switch (GetRankOperator())
        {
            case RankOperator::Min:
                return Porting::Min(combined, rank);
            case RankOperator::Sum:
                return combined + rank;
            default:
                return Porting::Max(combined, rank);
        }
    }

    void GroupConsideration::ReportNotHoldingOtherThanOne(const AiCreationData& creationData) const
    {
        SpecificationNode& node = creationData.GetNode();

        creationData.ReportError("Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " +
                                 node.GetNameSpelling() + " element's BooleanOperator is Not and it holds " +
                                 Porting::FormatInvariant(static_cast<int>(GetConsiderations().size())) +
                                 " considerations, where a Not group holds exactly one consideration and several go "
                                 "inside an Or or And group");
    }

    void GroupConsideration::WarnWhenATuningFixesTheAnswer(const AiCreationData& creationData) const
    {
        if (GetBooleanOperator() == BooleanOperator::And)
        {
            return;
        }

        const std::vector<std::unique_ptr<ConsiderationBase>>& held = GetConsiderations();

        for (std::size_t index = 0; index < held.size(); index++)
        {
            // In the C#, a Stryker directive stands here, turning off a mutant of a pattern whose variable is used after
            // the if, which does not compile. Stryker does not run on the C++.
            // Port: the type pattern is not TuningConsideration tuning is AsTuningConsideration, null for any other
            // consideration, since the port has no RTTI.
            const TuningConsideration* tuning = held[index]->AsTuningConsideration();

            if (tuning == nullptr)
            {
                continue;
            }

            bool allows = tuning->GetWeights().GetMultiplier() > 0.0f;

            if (!allows && GetBooleanOperator() == BooleanOperator::Or)
            {
                continue;
            }

            SpecificationNode& node = creationData.GetNode();
            std::string does = allows ? "allows" : "vetoes";
            std::string outcome = allows && GetBooleanOperator() == BooleanOperator::Not ? "vetoes" : "allows";

            creationData.ReportWarning("Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " +
                                       node.GetNameSpelling() + " element's BooleanOperator is " +
                                       std::string(ToString(GetBooleanOperator())) + " and it holds a Tuning that " +
                                       does + ", so it " + outcome + " the option on every cycle");
            return;
        }
    }

    std::string_view GroupConsideration::GetTypeName() const
    {
        return "GroupConsideration";
    }
}
