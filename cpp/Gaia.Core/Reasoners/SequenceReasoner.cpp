#include "Reasoners/SequenceReasoner.h"

#include <cstddef>

#include "Factories/ConceptualAbstraction.h"
#include "Factories/DescriptionBuilder.h"

namespace Gaia::Core::Reasoners
{
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;

    struct SequenceReasoner::StaticFields
    {
        ComponentDescription Description =
            DescriptionBuilder(ConceptualAbstraction::Reasoners,
                               "Runs its options one after another, each until it is done.")
                .Add(OptionSlot())
                .Build();
    };

    const SequenceReasoner::StaticFields& SequenceReasoner::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const ComponentDescription& SequenceReasoner::Description()
    {
        return GetStaticFields().Description;
    }

    SequenceReasoner::SequenceReasoner() = default;

    bool SequenceReasoner::IsDone() const
    {
        return _currentIndex >= static_cast<int>(GetMutableOptions().size());
    }

    bool SequenceReasoner::IsSelectionDone() const
    {
        return IsDone();
    }

    void SequenceReasoner::OnEnable()
    {
        _currentIndex = 0;
    }

    void SequenceReasoner::Think()
    {
        // Stay with SelectedOption until its IsDone is true. This is the only reasoner whose decision depends on
        // what it chose last cycle rather than only on the current situation.
        if (GetSelectedOption() != nullptr && !GetSelectedOption()->IsDone())
        {
            return;
        }

        // An instantaneous step is done the moment it is selected, so stepping keeps going until it reaches a step
        // with work left or runs out of options. A step passed this way receives Select and Deselect with no Update
        // between, which is why an instantaneous action completes its work in OnSelect. The option that just
        // finished is the one at _currentIndex, and nothing selected means the sequence has either not started or
        // already run off its end, neither of which is a step to move past.
        do
        {
            if (GetSelectedOption() != nullptr)
            {
                _currentIndex++;
            }

            // Running off the end leaves the index past the last option, which is what makes IsDone report
            // true. The sequence stays finished until it is enabled again rather than looping.
            SelectOption(_currentIndex < static_cast<int>(GetMutableOptions().size())
                             ? GetMutableOptions()[static_cast<std::size_t>(_currentIndex)].get()
                             : nullptr);
        } while (GetSelectedOption() != nullptr && GetSelectedOption()->IsDone());
    }

    std::string_view SequenceReasoner::GetTypeName() const
    {
        return "SequenceReasoner";
    }
}
