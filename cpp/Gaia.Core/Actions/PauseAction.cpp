#include "Actions/PauseAction.h"

namespace Gaia::Core::Actions
{
    using Services::Time::ITimeSource;
    using Services::Time::Seconds;

    PauseAction::PauseAction() : PauseAction(Seconds(0.0f))
    {
    }

    PauseAction::PauseAction(Seconds duration)
    {
        SetDuration(duration);
    }

    Seconds PauseAction::GetDuration() const
    {
        return _duration;
    }

    void PauseAction::SetDuration(Seconds value)
    {
        _duration = value;
    }

    ITimeSource& PauseAction::GetTimeSource() const
    {
        return *_timeSource;
    }

    void PauseAction::SetTimeSource(ITimeSource& value)
    {
        _timeSource = &value;
    }

    bool PauseAction::IsDone() const
    {
        if (!_isRunning)
        {
            return true;
        }

        return GetTimeSource().GetCurrentTime() - _startTime >= GetDuration();
    }

    // Pending loading: OnInit.

    void PauseAction::OnSelect()
    {
        _startTime = GetTimeSource().GetCurrentTime();
        _isRunning = true;
    }

    void PauseAction::OnDeselect()
    {
        _isRunning = false;
    }

    std::string_view PauseAction::GetTypeName() const
    {
        return "PauseAction";
    }
}
