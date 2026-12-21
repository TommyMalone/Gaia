#include "Considerations/GroupConsiderationBase.h"

#include "Factories/AiCreationData.h"
#include "Factories/ConceptualAbstraction.h"

namespace Gaia::Core::Considerations
{
    using Factories::AiCreationData;
    using Factories::ConceptualAbstraction;
    using Factories::SlotDescription;
    using WeightFunctions::WeightValues;

    struct GroupConsiderationBase::StaticFields
    {
        SlotDescription ConsiderationSlot = SlotDescription("Consideration", "Consideration",
                                                            ConceptualAbstraction::Considerations, 0,
                                                            SlotDescription::Unbounded);
    };

    const GroupConsiderationBase::StaticFields& GroupConsiderationBase::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const SlotDescription& GroupConsiderationBase::ConsiderationSlot()
    {
        return GetStaticFields().ConsiderationSlot;
    }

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

    bool GroupConsiderationBase::OnInit(AiCreationData& creationData)
    {
        if (!_set.Init(creationData))
        {
            return false;
        }

        return OnGroupInit(creationData);
    }

    bool GroupConsiderationBase::OnGroupInit([[maybe_unused]] AiCreationData& creationData)
    {
        return true;
    }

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
