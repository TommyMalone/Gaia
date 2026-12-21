#pragma once

#include <limits>
#include <optional>
#include <string>
#include <string_view>

#include "Factories/ConceptualAbstraction.h"
#include "Strings/AiString.h"

namespace Gaia::Core::Factories
{
    class ComponentDescription;

    /// <summary>One kind of child element a component reads, described for a tool that offers what may be added there.</summary>
    /// <remarks>
    ///     A slot of a conceptual abstraction holds a component the factory of that abstraction builds, picked by the
    ///     child's Type. An inline slot holds a structural element the owner parses itself, with no Type, and carries that
    ///     element's description. The True and False elements of a Boolean weight function each fill an inline slot.
    /// </remarks>
    // Port: an immutable value, copied where the C# hands out the same object, since a copy reads the same. An inline
    // slot points at the description it was given, which the caller keeps alive for as long as the slot is read.
    class SlotDescription final
    {
    public:
        /// <summary>The MaxCount of a slot that takes any number of children.</summary>
        static constexpr int Unbounded = (std::numeric_limits<int>::max)();

        /// <summary>Describes a slot filled by a component of the given conceptual abstraction.</summary>
        /// <exception cref="GAIA_ASSERT">The spelling does not spell the name.</exception>
        SlotDescription(
            Strings::AiString name,
            std::string_view spelling,
            ConceptualAbstraction abstraction,
            int minCount,
            int maxCount);

        /// <summary>Describes a slot filled by a structural element the owner parses itself, with the given description.</summary>
        /// <exception cref="GAIA_ASSERT">The spelling does not spell the name.</exception>
        // Port: the parameter inline is inline_, since inline is a C++ keyword. The slot points at the description, which
        // the caller keeps alive.
        SlotDescription(Strings::AiString name, std::string_view spelling, const ComponentDescription& inline_,
                        int minCount, int maxCount);

        // Port only: a description made for the call alone would be gone before the slot is read, so the call is refused
        // where it is compiled. The C# slot keeps such a description alive by its reference.
        SlotDescription(Strings::AiString name, std::string_view spelling, const ComponentDescription&& inline_,
                        int minCount, int maxCount) = delete;

    private:
        /// <summary>Keeps what both public constructors share, the check on the spelling.</summary>
        /// <exception cref="GAIA_ASSERT">The spelling does not spell the name.</exception>
        SlotDescription(
            Strings::AiString name,
            std::string_view spelling,
            std::optional<ConceptualAbstraction> abstraction,
            const ComponentDescription* inline_,
            int minCount,
            int maxCount);

    public:
        /// <summary>The element name the component reads the children by.</summary>
        Strings::AiString GetName() const;

        /// <summary>The element name as a document writes it.</summary>
        const std::string& GetSpelling() const;

        /// <summary>The conceptual abstraction whose factory builds a child of this slot, or null for an inline slot.</summary>
        std::optional<ConceptualAbstraction> GetAbstraction() const;

        /// <summary>The description of the structural element this slot holds, or null for a slot of a conceptual abstraction.</summary>
        const ComponentDescription* GetInline() const;

        /// <summary>The fewest children the slot takes, 0 for an optional child.</summary>
        int GetMinCount() const;

        /// <summary>The most children the slot takes, or <see cref="Unbounded" />.</summary>
        int GetMaxCount() const;

    private:
        // Backing fields of the auto-properties above.
        Strings::AiString _name;
        std::string _spelling;
        std::optional<ConceptualAbstraction> _abstraction;
        const ComponentDescription* _inline_;
        int _minCount;
        int _maxCount;
    };
}
