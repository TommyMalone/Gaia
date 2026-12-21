// Port only: this file has no C# twin. See SameDescription.h.

#include "Helpers/SameDescription.h"

#include <cstddef>

namespace Gaia::Core::HostSpecs::Helpers
{
    using Factories::AttributeDescription;
    using Factories::ComponentDescription;
    using Factories::SlotDescription;

    bool IsSameAttribute(const AttributeDescription& actual, const AttributeDescription& expected)
    {
        return actual.GetName() == expected.GetName() && actual.GetSpelling() == expected.GetSpelling() &&
               actual.GetKind() == expected.GetKind() && actual.IsRequired() == expected.IsRequired() &&
               actual.GetDefaultText() == expected.GetDefaultText() && actual.GetSummary() == expected.GetSummary() &&
               actual.GetChoices() == expected.GetChoices() && actual.GetVariableKind() == expected.GetVariableKind();
    }

    bool IsSameSlot(const SlotDescription& actual, const SlotDescription& expected)
    {
        return actual.GetName() == expected.GetName() && actual.GetSpelling() == expected.GetSpelling() &&
               actual.GetAbstraction() == expected.GetAbstraction() && actual.GetInline() == expected.GetInline() &&
               actual.GetMinCount() == expected.GetMinCount() && actual.GetMaxCount() == expected.GetMaxCount();
    }

    bool IsSameDescription(const ComponentDescription& actual, const ComponentDescription& expected)
    {
        if (actual.GetAbstraction() != expected.GetAbstraction() || actual.GetSummary() != expected.GetSummary() ||
            actual.GetAttributes().size() != expected.GetAttributes().size() ||
            actual.GetSlots().size() != expected.GetSlots().size())
        {
            return false;
        }

        for (std::size_t index = 0; index < actual.GetAttributes().size(); index++)
        {
            if (!IsSameAttribute(actual.GetAttributes()[index], expected.GetAttributes()[index]))
            {
                return false;
            }
        }

        for (std::size_t index = 0; index < actual.GetSlots().size(); index++)
        {
            if (!IsSameSlot(actual.GetSlots()[index], expected.GetSlots()[index]))
            {
                return false;
            }
        }

        return true;
    }
}
