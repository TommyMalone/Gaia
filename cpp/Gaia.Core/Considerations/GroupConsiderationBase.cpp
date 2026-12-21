#include "Considerations/GroupConsiderationBase.h"

namespace Gaia::Core::Considerations
{
    using WeightFunctions::WeightValues;

    // Pending loading: ConsiderationSlot.

    GroupConsiderationBase::GroupConsiderationBase() = default;

    GroupConsiderationBase::GroupConsiderationBase(std::vector<std::unique_ptr<ConsiderationBase>> considerations)
    {
        for (std::unique_ptr<ConsiderationBase>& consideration : considerations)
        {
            _set.Add(std::move(consideration));
        }
    }

    const std::vector<std::unique_ptr<ConsiderationBase>>& GroupConsiderationBase::GetConsiderations() const
    {
        return _set.GetConsiderations();
    }

    bool GroupConsiderationBase::HasTuning() const
    {
        return _set.HasTuning();
    }

    WeightValues GroupConsiderationBase::GetTotals() const
    {
        return WeightValues(_set.GetAddend(), _set.GetMultiplier(), _set.GetRank());
    }

    // Pending loading: OnInit.

    // Pending loading: OnGroupInit.

    void GroupConsiderationBase::OnAttach(Options::OptionBase& option)
    {
        _set.AttachTo(option);
    }

    void GroupConsiderationBase::Calculate()
    {
        _set.Calculate();
        SetWeights(CombineWeights());
    }

    void GroupConsiderationBase::OnSelect()
    {
        _set.Select();
    }

    void GroupConsiderationBase::OnDeselect()
    {
        _set.Deselect();
    }

    const GroupConsiderationBase* GroupConsiderationBase::AsGroupConsiderationBase() const
    {
        return this;
    }
}
