#include "Actions/ActionBase.h"

#include <string>

#include "Factories/AiCreationData.h"
#include "Specifications/SpecificationNode.h"
#include "Services/Log/LogSeverity.h"
#include "Services/Log/LogSinkExtensions.h"

namespace Gaia::Core::Actions
{
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Services::Log::ILogSink;
    using Services::Log::LogSeverity;
    using Strings::AiString;

    struct ActionBase::StaticFields
    {
        AttributeDescription NameAttribute = AttributeDescription::Required("Name", "Name", AttributeKind::String,
                                                                            "What the action is called in the log.");
    };

    const ActionBase::StaticFields& ActionBase::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    constinit Services::Log::TraceLogSink ActionBase::DefaultLogSink;

    ActionBase::ActionBase() = default;

    ActionBase::~ActionBase() = default;

    const AttributeDescription& ActionBase::NameAttribute()
    {
        return GetStaticFields().NameAttribute;
    }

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

    bool ActionBase::Init(AiCreationData& creationData)
    {
        // Port only: the local the C# declares inside the call as out string name.
        std::string name;

        if (!creationData.GetNode().ReadString(NameAttribute().GetName(), name))
        {
            return false;
        }

        SetName(name);
        SetLogSink(creationData.GetLogSink());
        SetLogChannel(creationData.GetLogChannel());

        return OnInit(creationData);
    }

    bool ActionBase::OnInit([[maybe_unused]] AiCreationData& creationData)
    {
        return true;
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
