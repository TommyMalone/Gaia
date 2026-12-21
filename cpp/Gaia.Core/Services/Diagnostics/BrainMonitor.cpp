#include "Services/Diagnostics/BrainMonitor.h"

#include <string>

#include "Actions/ActionBase.h"
#include "Actions/SubreasonerAction.h"
#include "Brains/Brain.h"
#include "Options/OptionBase.h"
#include "Reasoners/ReasonerBase.h"

namespace Gaia::Core::Services::Diagnostics
{
    using Actions::ActionBase;
    using Actions::SubreasonerAction;
    using Brains::Brain;
    using Options::OptionBase;
    using Reasoners::ReasonerBase;
    using Strings::AiString;

    BrainMonitor::BrainMonitor(const MonitorSettings& settings) : _settings(settings)
    {
    }

    const MonitorSettings& BrainMonitor::GetSettings() const
    {
        return _settings;
    }

    AiString BrainMonitor::GetLogChannel() const
    {
        return _logChannel;
    }

    void BrainMonitor::SetLogChannel(AiString value)
    {
        _logChannel = value;
    }

    long long BrainMonitor::GetCycleIndex() const
    {
        return _cycleIndex;
    }

    void BrainMonitor::SetCycleIndex(long long value)
    {
        _cycleIndex = value;
    }

    const std::vector<ReasonerMonitor*>& BrainMonitor::GetReasonerMonitors() const
    {
        return _reasonerMonitors;
    }

    void BrainMonitor::Attach(Brain& brain)
    {
        SetLogChannel(brain.GetLogChannel());
        _reasonerMonitors.clear();

        if (brain.GetRootReasoner() != nullptr)
        {
            Walk(*brain.GetRootReasoner(), "");
        }
    }

    void BrainMonitor::BeginCycle()
    {
        SetCycleIndex(GetCycleIndex() + 1);
    }

    void BrainMonitor::Walk(ReasonerBase& reasoner, std::string_view path)
    {
        ReasonerMonitor* monitor = reasoner.GetMonitor();

        if (monitor == nullptr || monitor->GetBrainMonitor() != this)
        {
            // Port only: madeMonitor owns the monitor the C# object initializer makes, until _madeReasonerMonitors keeps
            // it alive while the reasoner names it, as the garbage collector does in C#.
            auto madeMonitor = std::make_unique<ReasonerMonitor>(GetSettings());
            madeMonitor->SetBrainMonitor(this);
            madeMonitor->SetPath(std::string(path));
            monitor = madeMonitor.get();
            _madeReasonerMonitors.push_back(std::move(madeMonitor));
            reasoner.SetMonitor(monitor);
        }

        _reasonerMonitors.push_back(monitor);

        for (const std::unique_ptr<OptionBase>& option : reasoner.GetMutableOptions())
        {
            for (const std::unique_ptr<ActionBase>& action : option->GetActions())
            {
                // Port: C# tests the type with is, and the port has no RTTI, so the action answers it. The C# pattern
                // names only the reasoner, so the pointer takes its type's name.
                const SubreasonerAction* subreasonerAction = action->AsSubreasonerAction();

                if (subreasonerAction != nullptr && subreasonerAction->GetReasoner() != nullptr)
                {
                    ReasonerBase* nested = subreasonerAction->GetReasoner();
                    Walk(*nested, path.empty() ? option->GetName().GetText()
                                               : std::string(path) + "/" + option->GetName().GetText());
                }
            }
        }
    }
}
