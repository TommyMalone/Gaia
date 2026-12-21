#pragma once

// Port only: this file has no C# twin. The port copies a description where the C# hands out the same object, so a spec
// that asserts Is.SameAs on one asserts here that the two read the same in every field.

#include <Factories/AttributeDescription.h>
#include <Factories/ComponentDescription.h>
#include <Factories/SlotDescription.h>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>Whether the two attribute descriptions agree in every field.</summary>
    bool IsSameAttribute(const Factories::AttributeDescription& actual, const Factories::AttributeDescription& expected);

    /// <summary>
    ///     Whether the two slot descriptions agree in every field, an inline slot pointing at the same description.
    /// </summary>
    bool IsSameSlot(const Factories::SlotDescription& actual, const Factories::SlotDescription& expected);

    /// <summary>Whether the two component descriptions agree in every field, attribute by attribute and slot by slot.</summary>
    bool IsSameDescription(const Factories::ComponentDescription& actual,
                           const Factories::ComponentDescription& expected);
}
