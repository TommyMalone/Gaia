#pragma once

#include <string_view>

#include "Factories/ComponentDescription.h"
#include "Reasoners/ReasonerBase.h"

namespace Gaia::Core::Reasoners
{
    /// <summary>
    ///     A reasoner that runs its options one at a time, in the order they were added, moving on when the selected
    ///     option's <see cref="OptionBase.IsDone" /> is true. It behaves much like a sequence node in a behavior tree. Every
    ///     option is executed when its turn comes, so the weights the considerations report play no part in which option runs.
    /// </summary>
    /// <remarks>
    ///     Each option of a sequence is one step. A step that is done the moment it is selected is instantaneous. A run
    ///     of instantaneous steps is passed in a single cycle rather than costing a cycle apiece, and
    ///     <see cref="Actions.ActionBase.IsDone" /> states what that requires of an action.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.3</seealso>
    class SequenceReasoner : public ReasonerBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

        // Port only: the public constructor, which C# gives the class without declaring one.
        SequenceReasoner();

    private:
        /// <summary>The position in the sequence, the index of the running option or of the next one to start.</summary>
        int _currentIndex = 0;

    public:
        /// <summary>True once the sequence has run off its last step. An empty sequence is done from the start.</summary>
        /// <remarks>
        ///     Done is read from the position in the sequence rather than from SelectedOption, since a sequence has nothing
        ///     selected both before its first cycle and after its last step. A parent SequenceReasoner checks the step holding
        ///     this sequence as soon as it selects that step, before this sequence has run a cycle, so reading done from nothing
        ///     being selected would skip the whole sequence.
        /// </remarks>
        bool IsDone() const override;

        // Internal to the library.
        /// <summary>The same as IsDone, since a sequence's selection is finished only once the sequence is.</summary>
        /// <remarks>
        ///     The sequence selects each step in turn, so its selected option being done finishes only that step. A
        ///     <see cref="Actions.SubreasonerAction" /> holding the sequence would otherwise report done as soon as one step
        ///     finished, before the sequence moved on to the next.
        /// </remarks>
        bool IsSelectionDone() const override;

    protected:
        /// <summary>Starts the sequence over, so that being enabled again runs it from the top.</summary>
        void OnEnable() override;

        /// <inheritdoc />
        void Think() override;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
