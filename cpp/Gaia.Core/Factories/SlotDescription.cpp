#include "Factories/SlotDescription.h"

#include "Porting/GaiaAssert.h"

namespace Gaia::Core::Factories
{
    using Strings::AiString;

    SlotDescription::SlotDescription(
        AiString name,
        std::string_view spelling,
        ConceptualAbstraction abstraction,
        int minCount,
        int maxCount) : SlotDescription(name, spelling, std::optional<ConceptualAbstraction>(abstraction), nullptr,
                                        minCount, maxCount)
    {
    }

    SlotDescription::SlotDescription(AiString name, std::string_view spelling, const ComponentDescription& inline_,
                                     int minCount, int maxCount)
        : SlotDescription(name, spelling, std::nullopt, &inline_, minCount, maxCount)
    {
    }

    SlotDescription::SlotDescription(
        AiString name,
        std::string_view spelling,
        std::optional<ConceptualAbstraction> abstraction,
        const ComponentDescription* inline_,
        int minCount,
        int maxCount)
    {
        AiString spelled = spelling;

        if (spelled != name)
        {
            GAIA_ASSERT(spelled == name, "The spelling \"" + std::string(spelling) +
                                             "\" does not spell the element name " + name.GetText() + ".");
            // Port only: once the assert is compiled out, the slot is kept as given, where the C# makes none, so the name
            // reads by the name and a tool writes the spelling.
        }

        _name = name;
        _spelling = spelling;
        _abstraction = abstraction;
        _inline_ = inline_;
        _minCount = minCount;
        _maxCount = maxCount;
    }

    AiString SlotDescription::GetName() const
    {
        return _name;
    }

    const std::string& SlotDescription::GetSpelling() const
    {
        return _spelling;
    }

    std::optional<ConceptualAbstraction> SlotDescription::GetAbstraction() const
    {
        return _abstraction;
    }

    const ComponentDescription* SlotDescription::GetInline() const
    {
        return _inline_;
    }

    int SlotDescription::GetMinCount() const
    {
        return _minCount;
    }

    int SlotDescription::GetMaxCount() const
    {
        return _maxCount;
    }
}
