#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "DataStores/DataStoreValueType.h"
#include "Factories/AttributeDescription.h"
#include "Factories/AttributeKind.h"
#include "Factories/ComponentDescription.h"
#include "Factories/ConceptualAbstraction.h"
#include "Factories/SlotDescription.h"

namespace Gaia::Core::Factories
{
    /// <summary>Collects the attributes and slots a component declares as fields and seals them into its description.</summary>
    /// <remarks>
    ///     <para>
    ///         A component declares its builder first, then one <see cref="AttributeDescription" /> or
    ///         <see cref="SlotDescription" /> field for each name of its own it loads by, each made through the builder. Its
    ///         description is the last field, set from <see cref="Build" />. C++ initializes the members of a component's
    ///         StaticFields in the order they are written, so every field made through or added to the builder above the
    ///         description is in it. The component's Init reads each name through its field, such as CircleRegion's
    ///         RadiusAttribute().GetName(), so the description is the one place a name is written.
    ///     </para>
    ///     <para>Each describing method takes the spelling alone and makes the <see cref="AiString" /> from it.</para>
    /// </remarks>
    // Port: the builder is moved, never copied, so a description is sealed from one builder only. Each describing method
    // hands back a copy of what it records.
    class DescriptionBuilder final
    {
    private:
        std::optional<ConceptualAbstraction> _abstraction;
        std::vector<AttributeDescription> _attributes;
        std::vector<SlotDescription> _slots;
        std::string _summary;

        bool _isBuilt = false;

    public:
        /// <summary>Starts the description of a component one of the conceptual abstractions builds.</summary>
        /// <param name="abstraction">The conceptual abstraction whose factory builds the component.</param>
        /// <param name="summary">One line saying what the component does, in a designer's words.</param>
        DescriptionBuilder(ConceptualAbstraction abstraction, std::string_view summary);

        /// <summary>Starts the description of a structural element its owner parses itself, such as a Keyframe.</summary>
        /// <param name="summary">One line saying what the element holds, in a designer's words.</param>
        explicit DescriptionBuilder(std::string_view summary);

        // Port only: the deleted copy and the move, since a builder seals one description and is chained by reference.
        DescriptionBuilder(const DescriptionBuilder&) = delete;
        DescriptionBuilder& operator=(const DescriptionBuilder&) = delete;
        DescriptionBuilder(DescriptionBuilder&&) = default;
        DescriptionBuilder& operator=(DescriptionBuilder&&) = default;

        /// <summary>Describes and records a required attribute of one of the seven typed kinds.</summary>
        /// <param name="spelling">The name as a document writes it.</param>
        /// <param name="kind">What the attribute is read as.</param>
        /// <param name="summary">One line saying what the attribute does, in a designer's words.</param>
        /// <exception cref="GAIA_ASSERT">The description has been built.</exception>
        AttributeDescription Required(std::string_view spelling, AttributeKind kind, std::string_view summary);

        /// <summary>Describes and records an optional attribute of one of the seven typed kinds.</summary>
        /// <param name="spelling">The name as a document writes it.</param>
        /// <param name="kind">What the attribute is read as.</param>
        /// <param name="defaultText">The value an absent attribute reads as, or null where absence means no value at all.</param>
        /// <param name="summary">One line saying what the attribute does, in a designer's words.</param>
        /// <exception cref="GAIA_ASSERT">The description has been built.</exception>
        AttributeDescription Optional(std::string_view spelling, AttributeKind kind,
                                      std::optional<std::string_view> defaultText, std::string_view summary);

        /// <summary>Describes and records an optional attribute read as one of the enumeration's names.</summary>
        /// <param name="spelling">The name as a document writes it.</param>
        /// <param name="defaultText">The name an absent attribute reads as, which is one of the enumeration's.</param>
        /// <param name="summary">One line saying what the attribute does, in a designer's words.</param>
        /// <typeparam name="TEnum">The enumeration whose names are the attribute's choices.</typeparam>
        /// <exception cref="GAIA_ASSERT">The description has been built.</exception>
        /// <exception cref="GAIA_ASSERT">
        ///     The enumeration carries the Flags attribute, has no members, or has two member
        ///     names that differ only in casing.
        /// </exception>
        // Port: TEnum is an enum that declares DescribeEnumeration(TEnum) beside its table of names, where C# constrains it
        // to struct, Enum.
        template <typename TEnum>
        AttributeDescription Enumeration(std::string_view spelling, std::string_view defaultText,
                                         std::string_view summary);

        /// <summary>Describes and records a required attribute naming a stored value that is read as the given kind.</summary>
        /// <param name="spelling">The name as a document writes it.</param>
        /// <param name="variableKind">The kind of stored value the name is read as.</param>
        /// <param name="summary">One line saying what the attribute does, in a designer's words.</param>
        /// <exception cref="GAIA_ASSERT">The description has been built.</exception>
        AttributeDescription VariableName(std::string_view spelling, DataStores::DataStoreValueType variableKind,
                                          std::string_view summary);

        /// <summary>Describes and records a slot filled by a component of the given conceptual abstraction.</summary>
        /// <param name="spelling">The element name as a document writes it.</param>
        /// <param name="abstraction">The conceptual abstraction whose factory builds a child of this slot.</param>
        /// <param name="minCount">The fewest children the slot takes, 0 for an optional child.</param>
        /// <param name="maxCount">The most children the slot takes, or <see cref="SlotDescription.Unbounded" />.</param>
        /// <exception cref="GAIA_ASSERT">The description has been built.</exception>
        SlotDescription Slot(std::string_view spelling, ConceptualAbstraction abstraction, int minCount, int maxCount);

        /// <summary>Describes and records a slot filled by a structural element this component parses itself.</summary>
        /// <param name="spelling">The element name as a document writes it.</param>
        /// <param name="inline_">The description of the structural element the slot holds.</param>
        /// <param name="minCount">The fewest children the slot takes, 0 for an optional child.</param>
        /// <param name="maxCount">The most children the slot takes, or <see cref="SlotDescription.Unbounded" />.</param>
        /// <exception cref="GAIA_ASSERT">The description has been built.</exception>
        // Port: the parameter inline is inline_, since inline is a C++ keyword. The slot points at the description, which
        // the caller keeps alive.
        SlotDescription Slot(std::string_view spelling, const ComponentDescription& inline_, int minCount,
                             int maxCount);

        // Port only: a description made for the call alone would be gone before the slot is read, so the call is refused
        // where it is compiled.
        SlotDescription Slot(std::string_view spelling, const ComponentDescription&& inline_, int minCount,
                             int maxCount) = delete;

        /// <summary>Records an attribute another type owns and reads by, such as the Store attribute of the creation data.</summary>
        /// <returns>This builder, so that several shared pieces are recorded in one expression.</returns>
        /// <exception cref="GAIA_ASSERT">The description has been built.</exception>
        DescriptionBuilder& Add(const AttributeDescription& attribute);

        /// <summary>Records a set of attributes another type owns and reads, such as the four of a set of weight values.</summary>
        /// <returns>This builder, so that several shared pieces are recorded in one expression.</returns>
        /// <exception cref="GAIA_ASSERT">The description has been built.</exception>
        DescriptionBuilder& Add(const std::vector<AttributeDescription>& attributes);

        /// <summary>Records a slot another type owns and reads by, such as the OriginTarget child of a region.</summary>
        /// <returns>This builder, so that several shared pieces are recorded in one expression.</returns>
        /// <exception cref="GAIA_ASSERT">The description has been built.</exception>
        DescriptionBuilder& Add(const SlotDescription& slot);

        /// <summary>Seals what was recorded into the description, the attributes and slots in the order they were made.</summary>
        /// <remarks>Every call after this one is refused, so what a component hands out is the description its fields went into.</remarks>
        /// <exception cref="GAIA_ASSERT">The description has already been built.</exception>
        ComponentDescription Build();

    private:
        /// <summary>Keeps an attribute in the order it was recorded and hands it back for the field that names it.</summary>
        /// <exception cref="GAIA_ASSERT">The description has been built.</exception>
        AttributeDescription Record(const AttributeDescription& attribute);

        /// <summary>Keeps a slot in the order it was recorded and hands it back for the field that names it.</summary>
        /// <exception cref="GAIA_ASSERT">The description has been built.</exception>
        SlotDescription Record(const SlotDescription& slot);

        /// <summary>Refuses every call that would change or reissue a description already handed out.</summary>
        /// <exception cref="GAIA_ASSERT">The description has been built.</exception>
        /// <returns>Port: true when the call was refused, so the caller returns where the C# throws.</returns>
        bool RefuseWhenBuilt();
    };
}

#include "Factories/DescriptionBuilder.inl"
