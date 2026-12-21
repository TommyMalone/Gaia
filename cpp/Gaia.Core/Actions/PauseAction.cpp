#include "Actions/PauseAction.h"

#include "Factories/AiCreationData.h"
#include "Factories/AttributeKind.h"
#include "Factories/ConceptualAbstraction.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Actions
{
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Services::Time::ITimeSource;
    using Services::Time::Seconds;
    using Specifications::SpecificationNode;

    struct PauseAction::StaticFields
    {
        // Port: the builder is moved out of the chain, since it is never copied.
        DescriptionBuilder Builder = std::move(
            DescriptionBuilder(ConceptualAbstraction::Actions, "Waits for a set time, then reports done.")
                .Add(NameAttribute()));

        AttributeDescription DurationAttribute =
            Builder.Required("Duration", AttributeKind::Float, "How long to wait, in seconds.");

        ComponentDescription Description = Builder.Build();
    };

    const PauseAction::StaticFields& PauseAction::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& PauseAction::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& PauseAction::DurationAttribute()
    {
        return GetStaticFields().DurationAttribute;
    }

    const ComponentDescription& PauseAction::Description()
    {
        return GetStaticFields().Description;
    }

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

    bool PauseAction::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        SetTimeSource(creationData.GetTimeSource());

        // Port only: the local the C# declares inside the call as out float duration.
        float duration = 0.0f;

        if (!node.ReadFloat(DurationAttribute().GetName(), duration))
        {
            return false;
        }

        SetDuration(Seconds(duration));
        return true;
    }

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
