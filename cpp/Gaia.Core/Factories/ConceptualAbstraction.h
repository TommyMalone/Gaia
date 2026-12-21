#pragma once

#include <array>
#include <string_view>

#include "Porting/EnumerationEntry.h"

namespace Gaia::Core::Factories
{
    /// <summary>
    ///     The conceptual abstractions a <see cref="FactorySet" /> builds, one per factory on the set. A conceptual
    ///     abstraction is one of the kinds of component a brain is composed from, as <see cref="IAiComponent" /> defines it.
    /// </summary>
    enum class ConceptualAbstraction
    {
        Actions,
        Considerations,
        Options,
        Reasoners,
        Regions,
        Targets,
        WeightFunctions,
    };

    // Port only: ConceptualAbstractionNames, every value of ConceptualAbstraction with the name C# gives it, in
    // declaration order. The one place a new value is added, read by ToString and by EnumerationTable.
    inline constexpr std::array<Porting::EnumerationEntry<ConceptualAbstraction>, 7> ConceptualAbstractionNames{{
        {ConceptualAbstraction::Actions, "Actions"},
        {ConceptualAbstraction::Considerations, "Considerations"},
        {ConceptualAbstraction::Options, "Options"},
        {ConceptualAbstraction::Reasoners, "Reasoners"},
        {ConceptualAbstraction::Regions, "Regions"},
        {ConceptualAbstraction::Targets, "Targets"},
        {ConceptualAbstraction::WeightFunctions, "WeightFunctions"},
    }};

    // Port only: DescribeEnumeration(ConceptualAbstraction), what C# reflection tells about the enum, found by
    // argument-dependent lookup where EnumerationTable reads it.
    constexpr Porting::EnumerationDefinition<ConceptualAbstraction, 7> DescribeEnumeration(ConceptualAbstraction)
    {
        return {"ConceptualAbstraction", false, ConceptualAbstractionNames};
    }

    // Port only: ToString(ConceptualAbstraction), the name C# prints for an enum value.
    std::string_view ToString(ConceptualAbstraction value);
}
