#include "Considerations/ConsiderationBase.h"

namespace Gaia::Core::Considerations
{
    ConsiderationBase::ConsiderationBase() = default;

    ConsiderationBase::~ConsiderationBase() = default;

    WeightFunctions::WeightValues ConsiderationBase::GetWeights() const
    {
        return _weights;
    }

    void ConsiderationBase::SetWeights(WeightFunctions::WeightValues value)
    {
        _weights = value;
    }

    bool ConsiderationBase::IsSelected() const
    {
        return _isSelected;
    }

    void ConsiderationBase::SetIsSelected(bool value)
    {
        _isSelected = value;
    }

    Options::OptionBase* ConsiderationBase::GetOption() const
    {
        return _option;
    }

    void ConsiderationBase::SetOption(Options::OptionBase* value)
    {
        _option = value;
    }

    bool ConsiderationBase::Init(Factories::AiCreationData& creationData)
    {
        return OnInit(creationData);
    }

    bool ConsiderationBase::OnInit([[maybe_unused]] Factories::AiCreationData& creationData)
    {
        return true;
    }

    void ConsiderationBase::AttachTo(Options::OptionBase& option)
    {
        SetOption(&option);
        OnAttach(option);
    }

    void ConsiderationBase::OnAttach([[maybe_unused]] Options::OptionBase& option)
    {
    }

    void ConsiderationBase::AttachChild(ConsiderationBase& child, Options::OptionBase& option)
    {
        child.AttachTo(option);
    }

    void ConsiderationBase::Select()
    {
        SetIsSelected(true);
        OnSelect();
    }

    void ConsiderationBase::OnSelect()
    {
    }

    void ConsiderationBase::Deselect()
    {
        SetIsSelected(false);
        OnDeselect();
    }

    void ConsiderationBase::OnDeselect()
    {
    }

    const TuningConsideration* ConsiderationBase::AsTuningConsideration() const
    {
        return nullptr;
    }

    const GroupConsiderationBase* ConsiderationBase::AsGroupConsiderationBase() const
    {
        return nullptr;
    }
}
