#pragma once

#include <memory>
#include <string_view>

#include "Actions/ActionBase.h"
#include "Actions/SubreasonerCompletion.h"
#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Factories/SlotDescription.h"
#include "Reasoners/ReasonerBase.h"

namespace Gaia::Core::Actions
{
    /// <summary>An action that holds a reasoner of its own. This allows a flat decision to become a hierarchy.</summary>
    /// <remarks>
    ///     A veto near the root, under a reasoner that selects by weight, reaches every level beneath it. Deselecting an
    ///     option deselects its actions and considerations, each subreasoner action among them disables the reasoner it holds,
    ///     and that reasoner deselects the option it was running.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.4</seealso>
    class SubreasonerAction final : public ActionBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::AttributeDescription& DoneWhenAttribute();

        static const Factories::AttributeDescription& NothingEligibleCycleLimitAttribute();

        static const Factories::SlotDescription& ReasonerSlot();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

    private:
        /// <summary>Counted for the NothingEligible rule, and restarted by any cycle that selects something.</summary>
        int _consecutiveCyclesNothingHasBeenEligible = 0;

    public:
        // Internal to the library.
        /// <summary>Creates an action with no reasoner, which does nothing until a configuration loads one.</summary>
        SubreasonerAction();

        // Internal to the library.
        /// <summary>Creates an action that runs the given reasoner while this action is selected.</summary>
        /// <remarks>Port: the action owns the reasoner.</remarks>
        explicit SubreasonerAction(std::unique_ptr<Reasoners::ReasonerBase> reasoner);

        /// <summary>The reasoner this action runs. Null means the action does nothing and IsDone is immediately true.</summary>
        Reasoners::ReasonerBase* GetReasoner() const;

        // Internal to the library.
        /// <summary>The reasoner this action runs. Null means the action does nothing and IsDone is immediately true.</summary>
        /// <remarks>Port: the action owns the reasoner, and frees the one it held before.</remarks>
        void SetReasoner(std::unique_ptr<Reasoners::ReasonerBase> value);

        /// <summary>When this action reports done, loaded from the DoneWhen attribute. Defaults to SelectedOptionDone.</summary>
        /// <remarks>
        ///     The rule is on the action rather than on the reasoner, because the same subtree can be wanted two ways. One
        ///     sequence wants its step to end as soon as the option the reasoner chose has finished, and another wants it to run
        ///     until nothing is eligible.
        /// </remarks>
        SubreasonerCompletion GetDoneWhen() const;

        // Internal to the library.
        /// <summary>When this action reports done, loaded from the DoneWhen attribute. Defaults to SelectedOptionDone.</summary>
        void SetDoneWhen(SubreasonerCompletion value);

        /// <summary>
        ///     How many consecutive cycles with nothing eligible end the step under the NothingEligible rule, loaded from the
        ///     NothingEligibleCycleLimit attribute. Defaults to 1 and must be at least 1.
        /// </summary>
        /// <remarks>
        ///     The attribute is refused under any other rule, since no other rule reads it. A cycle can have nothing eligible
        ///     while work remains, as when every option is vetoed by a consideration reading an entity list the host is partway
        ///     through rewriting. A limit above 1 keeps one such cycle from ending the step. The count restarts whenever the
        ///     reasoner selects something. A limit at or past the monitor's
        ///     <see cref="MonitorSettings.GetNothingEligibleForSelectionWarningWindow" /> makes the monitor log that warning
        ///     before the step ends, since the monitor reads a scoring reasoner with nothing selected as one with work left.
        /// </remarks>
        int GetNothingEligibleCycleLimit() const;

        // Internal to the library.
        /// <summary>
        ///     How many consecutive cycles with nothing eligible end the step under the NothingEligible rule, loaded from the
        ///     NothingEligibleCycleLimit attribute. Defaults to 1 and must be at least 1.
        /// </summary>
        void SetNothingEligibleCycleLimit(int value);

        /// <summary>True once the reasoner has run out of work, or once the DoneWhen rule is met.</summary>
        /// <remarks>
        ///     Nothing selected is never read as done on its own, since a cycle with nothing eligible is not completion, and
        ///     only the NothingEligible rule turns a run of such cycles into an end.
        /// </remarks>
        bool IsDone() const override;

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

        /// <summary>Calls Enable on Reasoner so that it begins making decisions, and restarts the nothing-eligible count.</summary>
        void OnSelect() override;

        /// <summary>Calls Disable on Reasoner, which deselects whatever option it was running.</summary>
        void OnDeselect() override;

        /// <summary>
        ///     Calls Update on Reasoner, so that every level of the tree decides once per cycle, and counts the cycles on
        ///     which it selected nothing.
        /// </summary>
        void OnUpdate() override;

    public:
        // Internal to the library.
        // Port only: answers this action, standing in for the type test in BrainMonitor.Walk.
        SubreasonerAction* AsSubreasonerAction() override;

    private:
        // Backing fields of the auto-properties above.
        std::unique_ptr<Reasoners::ReasonerBase> _reasoner;
        SubreasonerCompletion _doneWhen = SubreasonerCompletion::SelectedOptionDone;
        int _nothingEligibleCycleLimit = 1;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
