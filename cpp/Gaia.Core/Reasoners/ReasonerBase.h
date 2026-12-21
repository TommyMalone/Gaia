#pragma once

#include <memory>
#include <vector>

#include "Factories/IAiComponent.h"
#include "Factories/SlotDescription.h"
#include "Options/OptionBase.h"
#include "Services/Log/ILogSink.h"
#include "Services/Log/TraceLogSink.h"
#include "Strings/AiString.h"

namespace Gaia::Core::Services::Diagnostics
{
    class ReasonerMonitor;
}

namespace Gaia::Core::Specifications
{
    class SpecificationNode;
}

namespace Gaia::Core::Reasoners
{
    /// <summary>
    ///     A decision maker that chooses among a set of options and keeps one selected until something ends it. Each
    ///     cycle it rescores every option and lets the derived reasoner choose which, if any, to run.
    /// </summary>
    /// <seealso>"Modular AI", Section 8.5.3, Listing 8.3</seealso>
    class ReasonerBase : public Factories::IAiComponent
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

    protected:
        // Port only: the protected constructor, which keeps the class abstract as C# declares it.
        ReasonerBase();

    public:
        // Port only: the virtual destructor, since a brain owns its root reasoner through this base.
        virtual ~ReasonerBase();

        // Port only: the deleted copy, since a reasoner owns its options.
        ReasonerBase(const ReasonerBase&) = delete;
        ReasonerBase& operator=(const ReasonerBase&) = delete;

        /// <summary>Describes the Option children every reasoner's Init reads by, for a derived reasoner's description to add.</summary>
        static const Factories::SlotDescription& OptionSlot();

        /// <summary>The options this reasoner chooses among, in the order they were added.</summary>
        /// <remarks>
        ///     A read-only view of the same list MutableOptions holds, so a reader outside the library reaches a loaded
        ///     reasoner's options without reaching the list itself. A loop over this list allocates nothing, whether by index or
        ///     by a range for, so a host that reads it every tick may use either.
        /// </remarks>
        const std::vector<std::unique_ptr<Options::OptionBase>>& GetOptions() const;

        // Internal to the library, and protected to a game's derived class.
        /// <summary>The same options as their concrete list, for the loops that run every cycle.</summary>
        /// <remarks>
        ///     In C#, iterating a List through IReadOnlyList boxes its enumerator, and iterating the concrete list does not.
        ///     A C++ loop allocates nothing either way, and this keeps the C# split: the library loops over this and Options is
        ///     the view a reader outside it gets. It is protected so a game's own reasoner can loop the concrete list too, and
        ///     internal as well so the monitors, which record inside the cycle, loop it rather than Options. AddOption adds to
        ///     this list, and a game's own reasoner may add to it directly.
        /// </remarks>
        std::vector<std::unique_ptr<Options::OptionBase>>& GetMutableOptions();

        // Internal to the library, and protected to a game's derived class.
        // Port only: the const overload, so that a const member, such as SequenceReasoner's IsDone, reads the concrete
        // list as the C# reads MutableOptions.
        const std::vector<std::unique_ptr<Options::OptionBase>>& GetMutableOptions() const;

        /// <summary>The monitor recording this reasoner's decisions, or null when nothing is watching.</summary>
        /// <remarks>
        ///     Diagnostics are attached from code by a host, a <see cref="BrainMonitor" /> for a whole brain or this for one
        ///     reasoner, and never from configuration, since how closely a run is watched is a property of the run rather than of
        ///     the character. The setter is public for that reason. A <see cref="BrainMonitor" /> attached afterward replaces a
        ///     monitor set here by hand, so a host uses one or the other. A reasoner with no monitor pays one null check per
        ///     cycle.
        /// </remarks>
        Services::Diagnostics::ReasonerMonitor* GetMonitor() const;

        /// <summary>The monitor recording this reasoner's decisions, or null when nothing is watching.</summary>
        /// <remarks>
        ///     Port: the game owns a monitor it sets here, and keeps it alive for as long as it is set. A monitor a
        ///     BrainMonitor sets is owned by that BrainMonitor.
        /// </remarks>
        void SetMonitor(Services::Diagnostics::ReasonerMonitor* value);

        /// <summary>Where this reasoner reports the decisions it makes.</summary>
        /// <remarks>
        ///     The setter is public, as it is on <see cref="Brains.Brain" /> and <see cref="Actions.ActionBase" />, because a
        ///     host assembling a tree by hand has no factory to inject the services. Loading stamps them from the creation data,
        ///     so a loaded tree needs no hand wiring.
        /// </remarks>
        Services::Log::ILogSink& GetLogSink() const;

        /// <summary>Where this reasoner reports the decisions it makes.</summary>
        /// <remarks>Port: the game owns the sink, and keeps it alive for as long as the reasoner may report.</remarks>
        void SetLogSink(Services::Log::ILogSink& value);

        /// <summary>The character this reasoner decides for, which its entries are filed under.</summary>
        Strings::AiString GetLogChannel() const;

        /// <summary>The character this reasoner decides for, which its entries are filed under.</summary>
        void SetLogChannel(Strings::AiString value);

        /// <summary>True while the reasoner is allowed to decide.</summary>
        bool IsEnabled() const;

    private:
        /// <summary>True while the reasoner is allowed to decide.</summary>
        void SetIsEnabled(bool value);

    public:
        // Internal to the library, and protected to a game's derived class.
        /// <summary>
        ///     The roll in [0, 1) that decided the current cycle, or 0 on a cycle with nothing rolled. A reasoner that rolls
        ///     sets it from Think, and its monitor reads it.
        /// </summary>
        float GetLastDecisionRoll() const;

        // Internal to the library, and protected to a game's derived class.
        /// <summary>
        ///     The roll in [0, 1) that decided the current cycle, or 0 on a cycle with nothing rolled. A reasoner that rolls
        ///     sets it from Think, and its monitor reads it.
        /// </summary>
        void SetLastDecisionRoll(float value);

        /// <summary>The option this reasoner is currently running, or null if it is running none.</summary>
        Options::OptionBase* GetSelectedOption() const;

    private:
        /// <summary>The option this reasoner is currently running, or null if it is running none.</summary>
        void SetSelectedOption(Options::OptionBase* value);

    public:
        /// <summary>True once this reasoner has run out of work. The base reports false, since a scoring reasoner never finishes.</summary>
        /// <remarks>
        ///     Done means the reasoner ran out of work, not that nothing was eligible this cycle. A scoring reasoner chooses
        ///     by the weights its options report, which a <see cref="RuleBasedReasoner" /> and a
        ///     <see cref="DualUtilityReasoner" /> do, and a <see cref="SequenceReasoner" /> chooses by position. Selecting nothing
        ///     is a circumstance, such as every option vetoed for a cycle while the host rewrites a list, and treating it as
        ///     completion would let one such cycle advance a parent SequenceReasoner past unfinished work. A reasoner with an end
        ///     overrides this, a sequence once it is past its last step. A scoring reasoner never reads an option's IsDone in its
        ///     decision, and only a SequenceReasoner advances on it. An option a scoring reasoner selected ends when its
        ///     considerations veto it or score another option above it, and a finished option ends through the finished veto, an
        ///     <see cref="Considerations.ExecutionHistoryConsideration" /> whose Finished weight function reports Vetoed once the
        ///     option's IsDone is true.
        /// </remarks>
        virtual bool IsDone() const;

        // Internal to the library.
        /// <summary>
        ///     True once this reasoner's selected option is done. A <see cref="SubreasonerAction" /> under its default
        ///     SelectedOptionDone rule reports done when this is true.
        /// </summary>
        /// <remarks>
        ///     A reasoner that runs several of its options in turn, as a <see cref="SequenceReasoner" /> does, overrides this
        ///     so that the step ends only when the last of them is done.
        /// </remarks>
        virtual bool IsSelectionDone() const;

        /// <summary>Loads this reasoner's configuration from the creation data's node.</summary>
        /// <returns>True when the configuration loaded. False after reporting what went wrong.</returns>
        // Port: final, since the C# implements the interface with a member no derived reasoner overrides.
        bool Init(Factories::AiCreationData& creationData) final;

    protected:
        /// <summary>Loads the derived reasoner's own configuration, once the shared configuration and the Option children are in.</summary>
        /// <remarks>The base reports true, so a reasoner with nothing of its own to load leaves this alone.</remarks>
        /// <returns>True when the configuration loaded. False after reporting what went wrong.</returns>
        virtual bool OnInit(Factories::AiCreationData& creationData);

    private:
        /// <summary>Loads the configuration every reasoner shares, the reporting services and the Option children.</summary>
        /// <remarks>
        ///     The reasoner types differ in how they decide rather than in what they hold, so Init loads this for all of them
        ///     before OnInit.
        /// </remarks>
        bool LoadOptions(Factories::AiCreationData& creationData);

        /// <summary>Warns when a loaded option carries the name of an option loaded before it.</summary>
        /// <remarks>
        ///     A log line and a decision record identify an option by its name alone, so two options sharing one cannot be
        ///     told apart in either. Loading accepts it, since nothing about the decision itself is wrong.
        /// </remarks>
        void WarnWhenAnEarlierOptionSharesTheName(const Options::OptionBase& option,
                                                  const Specifications::SpecificationNode& node);

    public:
        /// <summary>Adds an option to the current set of options.</summary>
        /// <remarks>Port: the reasoner owns the option from here on.</remarks>
        void AddOption(std::unique_ptr<Options::OptionBase> option);

        /// <summary>Clears the current set of options.</summary>
        /// <remarks>
        ///     Port: the options are freed, except a selected one, which the reasoner keeps until it is deselected, as the
        ///     garbage collector keeps it in C# while SelectedOption still names it.
        /// </remarks>
        void Clear();

        /// <summary>Enables the reasoner. Called by <see cref="SubreasonerAction.Select" /> and <see cref="Brain.Enable" />.</summary>
        void Enable();

    protected:
        /// <summary>Called after the reasoner is enabled, so that subclasses can reset whatever state a run starts from.</summary>
        virtual void OnEnable();

    public:
        /// <summary>Disables the reasoner. Called by <see cref="SubreasonerAction.Deselect" /> and <see cref="Brain.Disable" />.</summary>
        void Disable();

    protected:
        /// <summary>
        ///     Called after the reasoner is disabled and SelectedOption has been deselected, so that subclasses can clean up
        ///     whatever state a run leaves behind.
        /// </summary>
        virtual void OnDisable();

        /// <summary>Sets SelectedOption. If null no option is selected.</summary>
        void SelectOption(Options::OptionBase* option);

    public:
        /// <summary>Runs one decision cycle while the reasoner is enabled.</summary>
        void Update();

    protected:
        /// <summary>The perception phase of the cycle, which presently senses nothing.</summary>
        void Sense();

        /// <summary>The decision phase of the cycle. Each reasoner overrides this to choose an option and hand it to SelectOption.</summary>
        virtual void Think();

        /// <summary>The acting phase of the cycle. Calls Update on SelectedOption so that its actions run.</summary>
        void Act();

    private:
        /// <summary>Calls Calculate on every option in Options.</summary>
        void EvaluateOptions();

        // Port only: the sink LogSink starts at, which the C# makes with new for each reasoner. A TraceLogSink holds no
        // state, so one serves them all.
        static Services::Log::TraceLogSink DefaultLogSink;

        // Port only: the selected option Clear took out of the list, kept alive until SelectOption deselects it.
        std::unique_ptr<Options::OptionBase> _clearedSelectedOption;

        // Backing fields of the auto-properties above.
        std::vector<std::unique_ptr<Options::OptionBase>> _mutableOptions;
        Services::Diagnostics::ReasonerMonitor* _monitor = nullptr;
        Services::Log::ILogSink* _logSink = &DefaultLogSink;
        Strings::AiString _logChannel = Strings::AiString::Empty;
        bool _isEnabled = false;
        float _lastDecisionRoll = 0.0f;
        Options::OptionBase* _selectedOption = nullptr;
    };
}
