#include "Brains/Brain.h"

#include "Services/Log/LogSinkExtensions.h"

namespace Gaia::Core::Brains
{
    using Blackboards::BrainBlackboard;
    using Reasoners::ReasonerBase;
    using Services::Log::ILogSink;
    using Strings::AiString;

    Services::Log::TraceLogSink Brain::DefaultLogSink;

    Brain::Brain() = default;

    Brain::Brain(std::unique_ptr<ReasonerBase> rootReasoner)
    {
        SetRootReasoner(std::move(rootReasoner));
    }

    BrainBlackboard& Brain::GetBlackboard()
    {
        return _blackboard;
    }

    ReasonerBase* Brain::GetRootReasoner() const
    {
        return _rootReasoner.get();
    }

    void Brain::SetRootReasoner(std::unique_ptr<ReasonerBase> value)
    {
        _rootReasoner = std::move(value);
    }

    ILogSink& Brain::GetLogSink() const
    {
        return *_logSink;
    }

    void Brain::SetLogSink(ILogSink& value)
    {
        _logSink = &value;
    }

    AiString Brain::GetLogChannel() const
    {
        return _logChannel;
    }

    void Brain::SetLogChannel(AiString value)
    {
        _logChannel = value;
    }

    bool Brain::IsEnabled() const
    {
        return _isEnabled;
    }

    void Brain::SetIsEnabled(bool value)
    {
        _isEnabled = value;
    }

    void Brain::Enable()
    {
        if (IsEnabled())
        {
            return;
        }

        // Not in the pilot: the refusal of a brain with a Fault, since the port throws none and no brain faults.

        SetIsEnabled(true);

        if (GetRootReasoner() == nullptr)
        {
            Services::Log::LogWarning(GetLogSink(), GetLogChannel(), "brain enabled with no root reasoner");
        }
        else
        {
            Services::Log::LogMessage(GetLogSink(), GetLogChannel(), "brain enabled");
        }

        // Not in the pilot: _monitor?.Attach(this), which attaches a monitor to the tree.

        if (GetRootReasoner() != nullptr)
        {
            GetRootReasoner()->Enable();
        }
    }

    void Brain::Disable()
    {
        if (!IsEnabled())
        {
            return;
        }

        SetIsEnabled(false);
        Services::Log::LogMessage(GetLogSink(), GetLogChannel(), "brain disabled");

        if (GetRootReasoner() != nullptr)
        {
            GetRootReasoner()->Disable();
        }
    }

    void Brain::Update()
    {
        if (!IsEnabled())
        {
            return;
        }

        // Not in the pilot: the FaultPolicy test and the catch that contains a fault, since the port throws none. The
        // cycle runs as it does under FaultPolicy.Rethrow, the C# default.
        RunCycle();
    }

    void Brain::RunCycle()
    {
        // Not in the pilot: _monitor?.BeginCycle(), which advances a monitor's cycle.

        if (GetRootReasoner() != nullptr)
        {
            GetRootReasoner()->Update();
        }
    }
}
