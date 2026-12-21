#include "Considerations/GroupConsideration.h"

#include "Porting/Numbers.h"

namespace Gaia::Core::Considerations
{
    using WeightFunctions::WeightValues;

    // Pending loading: Builder.

    // Pending loading: BooleanOperatorAttribute.

    // Pending loading: RankOperatorAttribute.

    // Pending loading: Description.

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

    // Pending loading: OnGroupInit.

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

    // Pending loading: ReportNotHoldingOtherThanOne.

    // Pending loading: WarnWhenATuningFixesTheAnswer.

    std::string_view GroupConsideration::GetTypeName() const
    {
        return "GroupConsideration";
    }
}
