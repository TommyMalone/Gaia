#include "Helpers/CountingAction.h"

namespace Gaia::Core::Tests::Helpers
{
    CountingAction::CountingAction() = default;

    bool CountingAction::IsDone() const
    {
        return false;
    }

    int CountingAction::GetSelectCount() const
    {
        return _selectCount;
    }

    int CountingAction::GetUpdateCount() const
    {
        return _updateCount;
    }

    int CountingAction::GetDeselectCount() const
    {
        return _deselectCount;
    }

    void CountingAction::OnSelect()
    {
        _selectCount++;
    }

    void CountingAction::OnDeselect()
    {
        _deselectCount++;
    }

    void CountingAction::OnUpdate()
    {
        _updateCount++;
    }

    std::string_view CountingAction::GetTypeName() const
    {
        return "CountingAction";
    }
}
