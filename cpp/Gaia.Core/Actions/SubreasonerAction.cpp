#include "Actions/SubreasonerAction.h"

namespace Gaia::Core::Actions
{
    using Reasoners::ReasonerBase;

    SubreasonerAction::SubreasonerAction() = default;

    SubreasonerAction::SubreasonerAction(std::unique_ptr<ReasonerBase> reasoner)
    {
        SetReasoner(std::move(reasoner));
    }

    ReasonerBase* SubreasonerAction::GetReasoner() const
    {
        return _reasoner.get();
    }

    void SubreasonerAction::SetReasoner(std::unique_ptr<ReasonerBase> value)
    {
        _reasoner = std::move(value);
    }

    SubreasonerCompletion SubreasonerAction::GetDoneWhen() const
    {
        return _doneWhen;
    }

    void SubreasonerAction::SetDoneWhen(SubreasonerCompletion value)
    {
        _doneWhen = value;
    }

    int SubreasonerAction::GetNothingEligibleCycleLimit() const
    {
        return _nothingEligibleCycleLimit;
    }

    void SubreasonerAction::SetNothingEligibleCycleLimit(int value)
    {
        _nothingEligibleCycleLimit = value;
    }

    bool SubreasonerAction::IsDone() const
    {
        if (GetReasoner() == nullptr || GetReasoner()->IsDone())
        {
            return true;
        }

        switch (GetDoneWhen())
        {
            case SubreasonerCompletion::SelectedOptionDone:
                return GetReasoner()->IsSelectionDone();
            case SubreasonerCompletion::NothingEligible:
                return _consecutiveCyclesNothingHasBeenEligible >= GetNothingEligibleCycleLimit();
            default:
                // ReasonerDone. The check above the switch is the whole of that rule.
                return false;
        }
    }

    // Pending loading: OnInit.

    void SubreasonerAction::OnSelect()
    {
        _consecutiveCyclesNothingHasBeenEligible = 0;

        if (GetReasoner() != nullptr)
        {
            GetReasoner()->Enable();
        }
    }

    void SubreasonerAction::OnDeselect()
    {
        if (GetReasoner() != nullptr)
        {
            GetReasoner()->Disable();
        }
    }

    void SubreasonerAction::OnUpdate()
    {
        if (GetReasoner() == nullptr)
        {
            return;
        }

        GetReasoner()->Update();
        _consecutiveCyclesNothingHasBeenEligible = GetReasoner()->GetSelectedOption() == nullptr
                                                       ? _consecutiveCyclesNothingHasBeenEligible + 1
                                                       : 0;
    }

    SubreasonerAction* SubreasonerAction::AsSubreasonerAction()
    {
        return this;
    }

    std::string_view SubreasonerAction::GetTypeName() const
    {
        return "SubreasonerAction";
    }
}
