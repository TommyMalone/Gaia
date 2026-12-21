#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "DataStores/DataStoreValueType.h"
#include "Factories/AttributeKind.h"
#include "Strings/AiString.h"

namespace Gaia::Core::Factories
{
    /// <summary>One attribute a component reads from its element, described for a tool that lists what the element may hold.</summary>
    /// <remarks>
    ///     The spelling is kept beside the name because an <see cref="AiString" /> holds only a hash, and its Text is
    ///     whichever casing <see cref="AiStringTable" /> met first, which need not be the casing a document writes.
    /// </remarks>
    // Port: an immutable value, copied where the C# hands out the same object, since a copy reads the same.
    class AttributeDescription final
    {
    private:
        /// <summary>
        ///     Keeps what the five static builders share, the check on the spelling. It stores what it is given and checks
        ///     nothing about the kind against the other arguments.
        /// </summary>
        /// <exception cref="GAIA_ASSERT">The spelling does not spell the name.</exception>
        AttributeDescription(
            Strings::AiString name,
            std::string_view spelling,
            AttributeKind kind,
            bool isRequired,
            std::optional<std::string_view> defaultText,
            std::string_view summary,
            const std::vector<std::string>* choices = nullptr,
            std::optional<DataStores::DataStoreValueType> variableKind = std::nullopt);

    public:
        /// <summary>The name the component reads the attribute by.</summary>
        Strings::AiString GetName() const;

        /// <summary>The name as a document writes it.</summary>
        const std::string& GetSpelling() const;

        /// <summary>What the attribute is read as.</summary>
        AttributeKind GetKind() const;

        /// <summary>True when the component fails to load without the attribute.</summary>
        bool IsRequired() const;

        /// <summary>
        ///     The text an absent attribute reads as, or null for a required attribute and for one whose absence means no
        ///     value.
        /// </summary>
        const std::optional<std::string>& GetDefaultText() const;

        /// <summary>One line saying what the attribute does, in a designer's words.</summary>
        const std::string& GetSummary() const;

        /// <summary>The names an Enumeration attribute may hold, or null for every other kind.</summary>
        const std::optional<std::vector<std::string>>& GetChoices() const;

        /// <summary>The kind of stored value a VariableName attribute is read as, or null for every other kind.</summary>
        std::optional<DataStores::DataStoreValueType> GetVariableKind() const;

        /// <summary>
        ///     The same attribute described with another default, for an element that reads an absent attribute as a default
        ///     of its own.
        /// </summary>
        /// <remarks>Public so that a game's component can describe a shared attribute under a default of its own.</remarks>
        AttributeDescription WithDefault(std::optional<std::string_view> defaultText) const;

        /// <summary>
        ///     Describes a required attribute of the given kind. An Enumeration and a VariableName have builders of their own
        ///     that carry what those kinds need, and this one does not check the kind.
        /// </summary>
        /// <exception cref="GAIA_ASSERT">The spelling does not spell the name.</exception>
        static AttributeDescription Required(Strings::AiString name, std::string_view spelling, AttributeKind kind,
                                             std::string_view summary);

        /// <summary>
        ///     Describes an optional attribute of the given kind, with its default as text or null. An Enumeration and a
        ///     VariableName have builders of their own that carry what those kinds need, and this one does not check the kind.
        /// </summary>
        /// <exception cref="GAIA_ASSERT">The spelling does not spell the name.</exception>
        static AttributeDescription Optional(
            Strings::AiString name,
            std::string_view spelling,
            AttributeKind kind,
            std::optional<std::string_view> defaultText,
            std::string_view summary);

        /// <summary>Describes an optional attribute read as one of the enumeration's names, taking the choices from the type.</summary>
        /// <exception cref="GAIA_ASSERT">The spelling does not spell the name.</exception>
        /// <exception cref="GAIA_ASSERT">
        ///     The enumeration carries the Flags attribute, has no members, or has two member
        ///     names that differ only in casing.
        /// </exception>
        // Port: TEnum is an enum that declares DescribeEnumeration(TEnum) beside its table of names, where C# constrains it
        // to struct, Enum.
        template <typename TEnum>
        static AttributeDescription Enumeration(
            Strings::AiString name,
            std::string_view spelling,
            std::string_view defaultText,
            std::string_view summary);

        /// <summary>Describes an optional attribute read as one of the given names, for choices no enumeration type lists.</summary>
        /// <remarks>
        ///     The choices are kept in the order given. The default is not checked against them, so the caller passes one of
        ///     the choices.
        /// </remarks>
        /// <exception cref="GAIA_ASSERT">The spelling does not spell the name.</exception>
        static AttributeDescription Enumeration(
            Strings::AiString name,
            std::string_view spelling,
            const std::vector<std::string>& choices,
            std::string_view defaultText,
            std::string_view summary);

        /// <summary>Describes a required attribute naming a stored value that is read as the given kind.</summary>
        /// <exception cref="GAIA_ASSERT">The spelling does not spell the name.</exception>
        static AttributeDescription VariableName(
            Strings::AiString name,
            std::string_view spelling,
            DataStores::DataStoreValueType variableKind,
            std::string_view summary);

    private:
        // Backing fields of the auto-properties above.
        Strings::AiString _name;
        std::string _spelling;
        AttributeKind _kind;
        bool _isRequired;
        std::optional<std::string> _defaultText;
        std::string _summary;
        std::optional<std::vector<std::string>> _choices;
        std::optional<DataStores::DataStoreValueType> _variableKind;
    };
}

#include "Factories/AttributeDescription.inl"
