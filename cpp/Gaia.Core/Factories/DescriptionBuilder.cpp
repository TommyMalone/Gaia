#include "Factories/DescriptionBuilder.h"

#include "Porting/GaiaAssert.h"

namespace Gaia::Core::Factories
{
    using DataStores::DataStoreValueType;

    DescriptionBuilder::DescriptionBuilder(ConceptualAbstraction abstraction, std::string_view summary)
    {
        _abstraction = abstraction;
        _summary = summary;
    }

    DescriptionBuilder::DescriptionBuilder(std::string_view summary)
    {
        _summary = summary;
    }

    AttributeDescription DescriptionBuilder::Required(std::string_view spelling, AttributeKind kind,
                                                      std::string_view summary)
    {
        return Record(AttributeDescription::Required(spelling, spelling, kind, summary));
    }

    AttributeDescription DescriptionBuilder::Optional(std::string_view spelling, AttributeKind kind,
                                                      std::optional<std::string_view> defaultText,
                                                      std::string_view summary)
    {
        return Record(AttributeDescription::Optional(spelling, spelling, kind, defaultText, summary));
    }

    AttributeDescription DescriptionBuilder::VariableName(std::string_view spelling, DataStoreValueType variableKind,
                                                          std::string_view summary)
    {
        return Record(AttributeDescription::VariableName(spelling, spelling, variableKind, summary));
    }

    SlotDescription DescriptionBuilder::Slot(std::string_view spelling, ConceptualAbstraction abstraction, int minCount,
                                             int maxCount)
    {
        return Record(SlotDescription(spelling, spelling, abstraction, minCount, maxCount));
    }

    SlotDescription DescriptionBuilder::Slot(std::string_view spelling, const ComponentDescription& inline_,
                                             int minCount, int maxCount)
    {
        return Record(SlotDescription(spelling, spelling, inline_, minCount, maxCount));
    }

    DescriptionBuilder& DescriptionBuilder::Add(const AttributeDescription& attribute)
    {
        Record(attribute);

        return *this;
    }

    DescriptionBuilder& DescriptionBuilder::Add(const std::vector<AttributeDescription>& attributes)
    {
        for (const AttributeDescription& attribute : attributes)
        {
            Record(attribute);
        }

        return *this;
    }

    DescriptionBuilder& DescriptionBuilder::Add(const SlotDescription& slot)
    {
        Record(slot);

        return *this;
    }

    ComponentDescription DescriptionBuilder::Build()
    {
        // Port only: once the assert is compiled out, a refused Build seals what was recorded again, so the caller is
        // handed the same description as before.
        RefuseWhenBuilt();
        _isBuilt = true;

        if (!_abstraction.has_value())
        {
            return ComponentDescription(_summary, _attributes, _slots);
        }

        return ComponentDescription(_abstraction.value(), _summary, _attributes, _slots);
    }

    AttributeDescription DescriptionBuilder::Record(const AttributeDescription& attribute)
    {
        if (RefuseWhenBuilt())
        {
            // Port only: once the assert is compiled out, a refused attribute is handed back unrecorded.
            return attribute;
        }

        _attributes.push_back(attribute);

        return attribute;
    }

    SlotDescription DescriptionBuilder::Record(const SlotDescription& slot)
    {
        if (RefuseWhenBuilt())
        {
            // Port only: once the assert is compiled out, a refused slot is handed back unrecorded.
            return slot;
        }

        _slots.push_back(slot);

        return slot;
    }

    bool DescriptionBuilder::RefuseWhenBuilt()
    {
        if (_isBuilt)
        {
            GAIA_ASSERT(!_isBuilt, "The description of " + _summary +
                                       " has been built, so it takes nothing further and is built only once.");
            return true;
        }

        return false;
    }
}
