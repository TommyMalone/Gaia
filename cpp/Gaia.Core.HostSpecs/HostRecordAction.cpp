#include "HostRecordAction.h"

#include <Factories/AiCreationData.h>
#include <Factories/AttributeKind.h>
#include <Factories/ConceptualAbstraction.h>
#include <Specifications/SpecificationNode.h>

namespace Gaia::Core::HostSpecs
{
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Specifications::SpecificationNode;
    using Strings::AiString;

    struct HostRecordAction::StaticFields
    {
        // Port: the builder is moved out of the chain, since it is never copied.
        DescriptionBuilder Builder = std::move(
            DescriptionBuilder(ConceptualAbstraction::Actions, "Records each selection it receives.").Add(NameAttribute()));

        AttributeDescription DoneAttribute = Builder.Optional("Done", AttributeKind::Bool, "true",
                                                              "Whether the action is done as soon as it is selected.");

        ComponentDescription Description = Builder.Build();
    };

    const HostRecordAction::StaticFields& HostRecordAction::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& HostRecordAction::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& HostRecordAction::DoneAttribute()
    {
        return GetStaticFields().DoneAttribute;
    }

    const ComponentDescription& HostRecordAction::Description()
    {
        return GetStaticFields().Description;
    }

    HostRecordAction::HostRecordAction(std::vector<std::string>& selections) : _selections(selections)
    {
    }

    HostRecordAction::HostRecordAction(AiString name, std::vector<std::string>& selections) : _selections(selections)
    {
        // Port: _selections is a reference, so it is bound before the body, where the C# sets it after the name.
        SetName(name);
    }

    bool HostRecordAction::IsDone() const
    {
        return _isDone;
    }

    bool HostRecordAction::OnInit(AiCreationData& creationData)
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

    void HostRecordAction::OnSelect()
    {
        _selections.push_back(GetName().GetText());
    }

    std::string_view HostRecordAction::GetTypeName() const
    {
        return "HostRecordAction";
    }
}
