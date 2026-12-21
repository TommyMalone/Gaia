#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "Factories/AttributeDescription.h"
#include "Factories/ConceptualAbstraction.h"
#include "Factories/SlotDescription.h"
#include "Strings/AiString.h"

namespace Gaia::Core::Specifications
{
    class SpecificationNode;
}

namespace Gaia::Core::Factories
{
    class AiCreationData;

    /// <summary>The attributes and child elements one element may hold, which the element is held to as it loads.</summary>
    /// <remarks>A component makes its description through a <see cref="DescriptionBuilder" />.</remarks>
    // Port: a value holding its attributes and slots by value, copied where the C# hands out the same object, since a
    // copy reads the same.
    class ComponentDescription final
    {
    public:
        /// <summary>Describes a component of the given conceptual abstraction.</summary>
        ComponentDescription(
            ConceptualAbstraction abstraction,
            std::string_view summary,
            const std::vector<AttributeDescription>& attributes,
            const std::vector<SlotDescription>& slots);

        /// <summary>
        ///     Describes a structural element that belongs to no conceptual abstraction, such as the True of a Boolean weight
        ///     function.
        /// </summary>
        ComponentDescription(
            std::string_view summary,
            const std::vector<AttributeDescription>& attributes,
            const std::vector<SlotDescription>& slots);

    private:
        ComponentDescription(
            std::optional<ConceptualAbstraction> abstraction,
            std::string_view summary,
            const std::vector<AttributeDescription>& attributes,
            const std::vector<SlotDescription>& slots);

    public:
        /// <summary>
        ///     The conceptual abstraction whose factory builds the component, or null for a structural element and for the
        ///     Brain.
        /// </summary>
        std::optional<ConceptualAbstraction> GetAbstraction() const;

        /// <summary>One line saying what the component does, in a designer's words.</summary>
        const std::string& GetSummary() const;

        /// <summary>The attributes the component reads, in the order the component declared them.</summary>
        const std::vector<AttributeDescription>& GetAttributes() const;

        /// <summary>The child elements the component takes, in the order the component declared them.</summary>
        const std::vector<SlotDescription>& GetSlots() const;

        // Internal to the library.
        /// <summary>
        ///     Refuses whatever the creation data's element carries that this description does not name, an attribute, a
        ///     child no slot names, or a child past its slot's MaxCount, and holds each child of an inline slot to that slot's
        ///     description the same way.
        /// </summary>
        /// <remarks>
        ///     The element is walked in document order, attributes first and children after. The first thing refused is
        ///     reported and ends the walk, so the check writes one line and the factories above add theirs. A child of a slot of a
        ///     conceptual abstraction is not entered, since its own factory checks it when the owner's Init builds it.
        /// </remarks>
        /// <param name="creationData">The creation data whose node is the element, and whose sink takes the report.</param>
        /// <param name="refusesType">
        ///     True to refuse a Type on the element, as the Brain and every inline element do, since nothing
        ///     chooses them by a Type. False where a factory chose the component by that Type.
        /// </param>
        /// <returns>True when nothing was refused. False after reporting the first thing that was.</returns>
        bool RefuseUndescribed(const AiCreationData& creationData, bool refusesType) const;

        // Internal to the library.
        /// <summary>
        ///     Refuses a slot the creation data's element leaves short of its MinCount, once the owner's Init has taken what
        ///     was there, and holds each child of an inline slot to that slot's description the same way.
        /// </summary>
        /// <remarks>
        ///     The slots are counted in the order the component declared them, and a slot whose MinCount is 0 is never
        ///     counted.
        /// </remarks>
        /// <param name="creationData">The creation data whose node is the element, and whose sink takes the report.</param>
        /// <returns>True when every minimum is met. False after reporting the first slot that falls short.</returns>
        bool RefuseShortSlots(const AiCreationData& creationData) const;

    private:
        /// <summary>Walks one element against this description, entering each inline child with its slot's description.</summary>
        bool RefuseUndescribed(const Specifications::SpecificationNode& node, const AiCreationData& creationData,
                               bool refusesType) const;

        /// <summary>
        ///     Counts one element's children against its slots' minimums, entering each inline child with its slot's
        ///     description.
        /// </summary>
        bool RefuseShortSlots(const Specifications::SpecificationNode& node, const AiCreationData& creationData) const;

        /// <summary>The attribute of the given name, or null when no attribute carries it.</summary>
        const AttributeDescription* FindAttribute(Strings::AiString name) const;

        /// <summary>The slot of the given name, or null when no slot carries it.</summary>
        const SlotDescription* FindSlot(Strings::AiString name) const;

        /// <summary>How many of the element's children before the given index carry the given name.</summary>
        static int CountEarlierSiblings(const Specifications::SpecificationNode& node, int index,
                                        Strings::AiString name);

        // Backing fields of the auto-properties above.
        std::optional<ConceptualAbstraction> _abstraction;
        std::string _summary;
        std::vector<AttributeDescription> _attributes;
        std::vector<SlotDescription> _slots;
    };
}
