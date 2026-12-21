#include "Actions/ActionBase.h"

#include "Services/Log/LogSeverity.h"
#include "Services/Log/LogSinkExtensions.h"

namespace Gaia::Core::Actions
{
    using Services::Log::ILogSink;
    using Services::Log::LogSeverity;
    using Strings::AiString;

    Services::Log::TraceLogSink ActionBase::DefaultLogSink;

    ActionBase::ActionBase() = default;

    ActionBase::~ActionBase() = default;

    AiString ActionBase::GetName() const
    {
        return _name;
    }

    void ActionBase::SetName(AiString value)
    {
        _name = value;
    }

    ILogSink& ActionBase::GetLogSink() const
    {
        return *_logSink;
    }

    void ActionBase::SetLogSink(ILogSink& value)
    {
        _logSink = &value;
    }

    AiString ActionBase::GetLogChannel() const
    {
        return _logChannel;
    }

    void ActionBase::SetLogChannel(AiString value)
    {
        _logChannel = value;
    }

    void ActionBase::Select()
    {
        if (GetLogSink().IsEnabled(LogSeverity::Message))
        {
            Services::Log::LogMessage(GetLogSink(), GetLogChannel(), GetName().GetText() + " started");
        }

        OnSelect();
    }

    void ActionBase::OnSelect()
    {
    }

    void ActionBase::Deselect()
    {
        if (GetLogSink().IsEnabled(LogSeverity::Message))
        {
            Services::Log::LogMessage(GetLogSink(), GetLogChannel(), GetName().GetText() + " stopped");
        }

        OnDeselect();
    }

    void ActionBase::OnDeselect()
    {
    }

    void ActionBase::Update()
    {
        OnUpdate();
    }

    void ActionBase::OnUpdate()
    {
    }

    SubreasonerAction* ActionBase::AsSubreasonerAction()
    {
        return nullptr;
    }
}
