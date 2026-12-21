#include "Factories/AttributeDescription.h"

#include "Porting/GaiaAssert.h"

namespace Gaia::Core::Factories
{
    using DataStores::DataStoreValueType;
    using Strings::AiString;

    AttributeDescription::AttributeDescription(
        AiString name,
        std::string_view spelling,
        AttributeKind kind,
        bool isRequired,
        std::optional<std::string_view> defaultText,
        std::string_view summary,
        const std::vector<std::string>* choices,
        std::optional<DataStoreValueType> variableKind)
    {
        AiString spelled = spelling;

        if (spelled != name)
        {
            GAIA_ASSERT(spelled == name, "The spelling \"" + std::string(spelling) +
                                             "\" does not spell the attribute name " + name.GetText() + ".");
            // Port only: once the assert is compiled out, the description is kept as given, where the C# makes none, so
            // the name reads by the name and a tool writes the spelling.
        }

        _name = name;
        _spelling = spelling;
        _kind = kind;
        _isRequired = isRequired;
        _defaultText = defaultText;
        _summary = summary;
        _choices = choices == nullptr ? std::nullopt : std::optional<std::vector<std::string>>(*choices);
        _variableKind = variableKind;
    }

    AiString AttributeDescription::GetName() const
    {
        return _name;
    }

    const std::string& AttributeDescription::GetSpelling() const
    {
        return _spelling;
    }

    AttributeKind AttributeDescription::GetKind() const
    {
        return _kind;
    }

    bool AttributeDescription::IsRequired() const
    {
        return _isRequired;
    }

    const std::optional<std::string>& AttributeDescription::GetDefaultText() const
    {
        return _defaultText;
    }

    const std::string& AttributeDescription::GetSummary() const
    {
        return _summary;
    }

    const std::optional<std::vector<std::string>>& AttributeDescription::GetChoices() const
    {
        return _choices;
    }

    std::optional<DataStoreValueType> AttributeDescription::GetVariableKind() const
    {
        return _variableKind;
    }

    AttributeDescription AttributeDescription::WithDefault(std::optional<std::string_view> defaultText) const
    {
        return AttributeDescription(GetName(), GetSpelling(), GetKind(), IsRequired(), defaultText, GetSummary(),
                                    GetChoices().has_value() ? &*GetChoices() : nullptr, GetVariableKind());
    }

    AttributeDescription AttributeDescription::Required(AiString name, std::string_view spelling, AttributeKind kind,
                                                        std::string_view summary)
    {
        return AttributeDescription(name, spelling, kind, true, std::nullopt, summary);
    }

    AttributeDescription AttributeDescription::Optional(
        AiString name,
        std::string_view spelling,
        AttributeKind kind,
        std::optional<std::string_view> defaultText,
        std::string_view summary)
    {
        return AttributeDescription(name, spelling, kind, false, defaultText, summary);
    }

    AttributeDescription AttributeDescription::Enumeration(
        AiString name,
        std::string_view spelling,
        const std::vector<std::string>& choices,
        std::string_view defaultText,
        std::string_view summary)
    {
        return AttributeDescription(name, spelling, AttributeKind::Enumeration, false, defaultText, summary, &choices);
    }

    AttributeDescription AttributeDescription::VariableName(
        AiString name,
        std::string_view spelling,
        DataStoreValueType variableKind,
        std::string_view summary)
    {
        return AttributeDescription(name, spelling, AttributeKind::VariableName, true, std::nullopt, summary, nullptr,
                                    variableKind);
    }
}
