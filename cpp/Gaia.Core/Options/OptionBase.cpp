#include "Options/OptionBase.h"

#include "Considerations/TuningConsideration.h"
#include "Porting/GaiaAssert.h"

namespace Gaia::Core::Options
{
    using Actions::ActionBase;
    using Considerations::ConsiderationBase;
    using Strings::AiString;
    using WeightFunctions::WeightValues;

    OptionBase::OptionBase()
    {
        _considerations.AttachTo(*this);
    }

    OptionBase::~OptionBase() = default;

    AiString OptionBase::GetName() const
    {
        return _name;
    }

    void OptionBase::SetName(AiString value)
    {
        _name = value;
    }

    bool OptionBase::IsSelected() const
    {
        return _isSelected;
    }

    void OptionBase::SetIsSelected(bool value)
    {
        _isSelected = value;
    }

    float OptionBase::GetWeight() const
    {
        return PassesScreening() ? _considerations.GetWeight() : 0.0f;
    }

    float OptionBase::GetRank() const
    {
        return _considerations.GetRank();
    }

    bool OptionBase::IsValid() const
    {
        return GetWeight() > 0.0f;
    }

    float OptionBase::GetScreeningWeight() const
    {
        return _screeningWeight;
    }

    void OptionBase::SetScreeningWeight(float value)
    {
        _screeningWeight = value;
    }

    float OptionBase::GetScreeningRank() const
    {
        return _screeningRank;
    }

    void OptionBase::SetScreeningRank(float value)
    {
        _screeningRank = value;
    }

    bool OptionBase::PassesScreening() const
    {
        return _considerations.GetRank() >= GetScreeningRank() && _considerations.GetWeight() >= GetScreeningWeight();
    }

    float OptionBase::GetWeightBeforeScreening() const
    {
        return _considerations.GetWeight();
    }

    const std::vector<std::unique_ptr<ConsiderationBase>>& OptionBase::GetConsiderations() const
    {
        return _considerations.GetConsiderations();
    }

    const std::vector<std::unique_ptr<ActionBase>>& OptionBase::GetActions() const
    {
        return _actions;
    }

    bool OptionBase::IsDone() const
    {
        for (const std::unique_ptr<ActionBase>& action : _actions)
        {
            if (!action->IsDone())
            {
                return false;
            }
        }

        return true;
    }

    void OptionBase::AddConsideration(std::unique_ptr<ConsiderationBase> consideration)
    {
        _considerations.Add(std::move(consideration));
    }

    void OptionBase::AddAction(std::unique_ptr<ActionBase> action)
    {
        // Port only: C# fails on a null action with a NullReferenceException. The C++ asserts, and refuses the
        // null once the assert is compiled out, rather than dereference it.
        if (action == nullptr)
        {
            GAIA_ASSERT(action != nullptr, "A null action cannot be added.");
            return;
        }

        _actions.push_back(std::move(action));
    }

    void OptionBase::EnsureTuningConsideration()
    {
        if (_considerations.HasTuning())
        {
            return;
        }

        AddConsideration(std::make_unique<Considerations::TuningConsideration>());
    }

    void OptionBase::Calculate()
    {
        _considerations.Calculate();

        SetScreeningWeight(0.0f);
        SetScreeningRank(WeightValues::NoRank);
    }

    void OptionBase::Select()
    {
        if (IsSelected())
        {
            return;
        }

        SetIsSelected(true);
        _considerations.Select();

        for (const std::unique_ptr<ActionBase>& action : _actions)
        {
            action->Select();
        }
    }

    void OptionBase::Deselect()
    {
        if (!IsSelected())
        {
            return;
        }

        SetIsSelected(false);
        _considerations.Deselect();

        for (const std::unique_ptr<ActionBase>& action : _actions)
        {
            action->Deselect();
        }
    }

    void OptionBase::Update()
    {
        for (const std::unique_ptr<ActionBase>& action : _actions)
        {
            action->Update();
        }
    }
}
