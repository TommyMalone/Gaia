#pragma once

// Port only: this file has no C# twin. The port copies a description into the factory it is registered with, so
// Is.SameAs on a description the set hands back is every field equal, through the public getters alone, as
// Gaia.Core.Tests' helper of the same name compares them.

#include <Factories/AttributeDescription.h>
#include <Factories/ComponentDescription.h>
#include <Factories/SlotDescription.h>

namespace Gaia::Core::HostSpecs::Helpers
{
    /// <summary>True when the two attributes have every field equal.</summary>
    bool IsSameAttribute(const Factories::AttributeDescription& actual, const Factories::AttributeDescription& expected);

    /// <summary>True when the two slots have every field equal, an inline slot pointing at the same description.</summary>
    bool IsSameSlot(const Factories::SlotDescription& actual, const Factories::SlotDescription& expected);

    /// <summary>True when the two descriptions have every field equal, attribute by attribute and slot by slot.</summary>
    bool IsSameDescription(const Factories::ComponentDescription& actual, const Factories::ComponentDescription& expected);
}
