#include "Helpers/RecordAction.h"

namespace Gaia::Core::Tests::Helpers
{
    RecordAction::RecordAction(std::vector<std::string>& log) : _log(log), _isDone(true)
    {
    }

    RecordAction::RecordAction(std::string_view name, std::vector<std::string>& log, bool isDone) :
        _log(log), _isDone(isDone)
    {
        SetName(name);
    }

    bool RecordAction::IsDone() const
    {
        return _isDone;
    }

    void RecordAction::OnSelect()
    {
        Record("Select");
    }

    void RecordAction::OnDeselect()
    {
        Record("Deselect");
    }

    void RecordAction::OnUpdate()
    {
        Record("Update");
    }

    void RecordAction::SetDone(bool isDone)
    {
        _isDone = isDone;
    }

    void RecordAction::Record(std::string_view phase)
    {
        _log.push_back(GetName().GetText() + "." + std::string(phase));
    }

    std::string_view RecordAction::GetTypeName() const
    {
        return "RecordAction";
    }
}
