#include "Helpers/RecordAction.h"

#include <Factories/AiCreationData.h>
#include <Factories/AttributeKind.h>
#include <Factories/ConceptualAbstraction.h>
#include <Specifications/SpecificationNode.h>

namespace Gaia::Core::Tests::Helpers
{
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Specifications::SpecificationNode;

    struct RecordAction::StaticFields
    {
        // Port: the builder is moved out of the chain, since it is never copied.
        DescriptionBuilder Builder = std::move(
            DescriptionBuilder(ConceptualAbstraction::Actions, "Records each lifecycle call it receives.")
                .Add(NameAttribute()));

        AttributeDescription DoneAttribute = Builder.Optional("Done", AttributeKind::Bool, "true",
                                                              "Whether the action is done as soon as it is selected.");

        ComponentDescription Description = Builder.Build();
    };

    const RecordAction::StaticFields& RecordAction::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& RecordAction::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& RecordAction::DoneAttribute()
    {
        return GetStaticFields().DoneAttribute;
    }

    const ComponentDescription& RecordAction::Description()
    {
        return GetStaticFields().Description;
    }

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

    bool RecordAction::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        if (node.HasAttribute(DoneAttribute().GetName()))
        {
            // Port only: the local the C# declares inside the call as out bool isDone.
            bool isDone = false;

            if (!node.ReadBool(DoneAttribute().GetName(), isDone))
            {
                return false;
            }

            _isDone = isDone;
        }

        return true;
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
