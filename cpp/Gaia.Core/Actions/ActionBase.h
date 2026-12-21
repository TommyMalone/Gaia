#pragma once

#include "Factories/AttributeDescription.h"
#include "Factories/IAiComponent.h"
#include "Services/Log/ILogSink.h"
#include "Services/Log/TraceLogSink.h"
#include "Strings/AiString.h"

namespace Gaia::Core::Actions
{
    class SubreasonerAction;

    /// <summary>
    ///     One thing an option does while it is selected, such as moving to a position or playing an animation. A derived
    ///     action starts its work in OnSelect, advances it in OnUpdate once per cycle, stops it in OnDeselect and reports
    ///     through IsDone when there is nothing left to do.
    /// </summary>
    /// <remarks>
    ///     The actions this library ships have internal constructors, so game code makes one by loading it through
    ///     <see cref="Factories.GaiaLoader" />.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.4, Listing 8.4</seealso>
    class ActionBase : public Factories::IAiComponent
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

    protected:
        // Port only: the protected constructor, which keeps the class abstract as C# declares it.
        ActionBase();

    public:
        // Port only: the virtual destructor, since an option owns its actions through this base.
        virtual ~ActionBase();

        // Port only: the deleted copy, since an action is shared by reference in C#.
        ActionBase(const ActionBase&) = delete;
        ActionBase& operator=(const ActionBase&) = delete;

        /// <summary>Describes the Name attribute Init reads by on every action, for a derived action's description to add.</summary>
        static const Factories::AttributeDescription& NameAttribute();

        /// <summary>What this action is called, which is how its entries are recognized in the log.</summary>
        Strings::AiString GetName() const;

        // Internal to the library, and protected to a game's derived class.
        /// <summary>What this action is called, which is how its entries are recognized in the log.</summary>
        void SetName(Strings::AiString value);

        /// <summary>Where this action reports what it is doing.</summary>
        Services::Log::ILogSink& GetLogSink() const;

        /// <summary>Where this action reports what it is doing.</summary>
        /// <remarks>Port: the game owns the sink, and keeps it alive for as long as the action may report.</remarks>
        void SetLogSink(Services::Log::ILogSink& value);

        /// <summary>The character this action belongs to, which its entries are filed under.</summary>
        Strings::AiString GetLogChannel() const;

        /// <summary>The character this action belongs to, which its entries are filed under.</summary>
        void SetLogChannel(Strings::AiString value);

        /// <summary>
        ///     True once this action has finished executing. Some actions (such as a looping animation) are never done, but
        ///     others (such as moving to a position) can be completed.
        /// </summary>
        /// <remarks>
        ///     An action may be deselected without ever having been updated, since a
        ///     <see cref="Reasoners.SequenceReasoner" /> passes a step that is done at selection, and any such steps after it, in
        ///     a single cycle, giving each one Select and Deselect with no Update between. An action that is done from the moment
        ///     it is selected therefore does all of its work in OnSelect.
        /// </remarks>
        virtual bool IsDone() const = 0;

        /// <summary>Loads this action's configuration from the creation data's node.</summary>
        /// <returns>True when the configuration loaded. False after reporting what went wrong.</returns>
        // Port: final, since the C# implements the interface with a member no derived action overrides.
        bool Init(Factories::AiCreationData& creationData) final;

    protected:
        /// <summary>Loads the derived action's own configuration.</summary>
        /// <remarks>
        ///     The factory has already refused whatever the description does not name, and the default returns true, so an
        ///     action with nothing of its own to load leaves this alone.
        /// </remarks>
        /// <returns>True when the configuration loaded. False after reporting what went wrong.</returns>
        virtual bool OnInit(Factories::AiCreationData& creationData);

    public:
        /// <summary>Starts the action.</summary>
        void Select();

    protected:
        /// <summary>Called when the action starts execution.</summary>
        virtual void OnSelect();

    public:
        /// <summary>Stops the action.</summary>
        void Deselect();

    protected:
        /// <summary>Called when the action stops execution.</summary>
        virtual void OnDeselect();

    public:
        /// <summary>Advances the action by one cycle.</summary>
        void Update();

    protected:
        /// <summary>Called every cycle while the action is selected.</summary>
        virtual void OnUpdate();

    public:
        // Internal to the library.
        // Port only: this action as a SubreasonerAction, or null for any other action, which BrainMonitor.Walk learns in
        // C# with a type pattern. The port has no RTTI, so SubreasonerAction overrides this to answer itself.
        virtual SubreasonerAction* AsSubreasonerAction();

    private:
        // Port only: the sink LogSink starts at, which the C# makes with new for each action. A TraceLogSink holds no
        // state, so one serves them all.
        static Services::Log::TraceLogSink DefaultLogSink;

        // Backing fields of the auto-properties above.
        Strings::AiString _name = Strings::AiString::Empty;
        Services::Log::ILogSink* _logSink = &DefaultLogSink;
        Strings::AiString _logChannel = Strings::AiString::Empty;
    };
}
