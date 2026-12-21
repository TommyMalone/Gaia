#pragma once

#include "Factories/IAiComponent.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::Options
{
    class OptionBase;
}

namespace Gaia::Core::Considerations
{
    // Port only: the two types the type tests below answer, declared here since each derives this class.
    class GroupConsiderationBase;
    class TuningConsideration;

    /// <summary>
    ///     One thing an option takes into account. Each cycle a consideration looks at the situation and reports an
    ///     addend, a multiplier and a rank as its <see cref="WeightValues" />, and what holds it, the option's
    ///     <see cref="ConsiderationSet" /> or a consideration holding considerations of its own, combines those into what the
    ///     option weighs.
    /// </summary>
    /// <remarks>
    ///     The considerations this library ships have internal constructors, so game code makes one by loading it through
    ///     <see cref="Factories.GaiaLoader" />.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.1, Listing 8.1</seealso>
    class ConsiderationBase : public Factories::IAiComponent
    {
    protected:
        // Port only: the protected constructor, which keeps the class abstract as C# declares it.
        ConsiderationBase();

    public:
        // Port only: the virtual destructor, since an option owns its considerations through this base.
        virtual ~ConsiderationBase();

        // Port only: the deleted copy, since a consideration is shared by reference in C#.
        ConsiderationBase(const ConsiderationBase&) = delete;
        ConsiderationBase& operator=(const ConsiderationBase&) = delete;

        /// <summary>The addend, multiplier and rank this consideration reported when Calculate last ran.</summary>
        WeightFunctions::WeightValues GetWeights() const;

    protected:
        /// <summary>The addend, multiplier and rank this consideration reported when Calculate last ran.</summary>
        void SetWeights(WeightFunctions::WeightValues value);

    public:
        /// <summary>True while the option this consideration belongs to is the one its reasoner has selected.</summary>
        bool IsSelected() const;

    private:
        /// <summary>True while the option this consideration belongs to is the one its reasoner has selected.</summary>
        void SetIsSelected(bool value);

    public:
        /// <summary>The option this consideration belongs to, or null until AttachTo has been called.</summary>
        /// <remarks>
        ///     Most considerations never look at this. It exists for the few that evaluate the option itself rather than the
        ///     world, such as <see cref="ExecutionHistoryConsideration" /> reading the option's <see cref="OptionBase.IsDone" />.
        /// </remarks>
        Options::OptionBase* GetOption() const;

    private:
        /// <summary>The option this consideration belongs to, or null until AttachTo has been called.</summary>
        void SetOption(Options::OptionBase* value);

    public:
        /// <summary>Loads this consideration's configuration from the creation data's node.</summary>
        /// <returns>True when the configuration loaded. False after reporting what went wrong.</returns>
        // Port: final, since the C# implements the interface with a member no derived consideration overrides.
        bool Init(Factories::AiCreationData& creationData) final;

    protected:
        /// <summary>Loads the derived consideration's own configuration.</summary>
        /// <remarks>
        ///     The factory has already refused whatever the description does not name, and the default returns true, so a
        ///     consideration with nothing of its own to load leaves this alone.
        /// </remarks>
        /// <returns>True when the configuration loaded. False after reporting what went wrong.</returns>
        virtual bool OnInit(Factories::AiCreationData& creationData);

    public:
        /// <summary>Called once per decision cycle to evaluate the situation and store the result in Weights.</summary>
        virtual void Calculate() = 0;

        // Internal to the library.
        /// <summary>
        ///     Sets Option, then calls OnAttach. Called by the <see cref="ConsiderationSet" /> that takes this consideration,
        ///     and by AttachChild.
        /// </summary>
        void AttachTo(Options::OptionBase& option);

    protected:
        /// <summary>
        ///     Called by AttachTo once Option is set, so a consideration that holds considerations of its own can pass the
        ///     option to each of them through AttachChild.
        /// </summary>
        /// <remarks>A consideration this one takes on after this has run is attached by calling AttachChild with Option.</remarks>
        virtual void OnAttach(Options::OptionBase& option);

        /// <summary>Attaches a consideration this one holds to the given option, setting its Option and running its OnAttach.</summary>
        /// <remarks>
        ///     It is static because a consideration in a game's own code may call a protected instance member only on its own
        ///     type, not on a ConsiderationBase it holds.
        /// </remarks>
        static void AttachChild(ConsiderationBase& child, Options::OptionBase& option);

    public:
        /// <summary>Called when the option this consideration scores is selected. Sets IsSelected, then OnSelect runs.</summary>
        void Select();

    protected:
        /// <summary>Called by Select once IsSelected is set, so a derived consideration can act on the moment.</summary>
        virtual void OnSelect();

    public:
        /// <summary>Called when the option this consideration scores is deselected. Clears IsSelected, then OnDeselect runs.</summary>
        void Deselect();

    protected:
        /// <summary>Called by Deselect once IsSelected is cleared, so a derived consideration can act on the moment.</summary>
        virtual void OnDeselect();

    public:
        // Internal to the library.
        // Port only: the type test C# writes as consideration is TuningConsideration. The port has no RTTI, so this
        // answers null and TuningConsideration overrides it to answer itself.
        virtual const TuningConsideration* AsTuningConsideration() const;

        // Internal to the library.
        // Port only: the type test C# writes as consideration is GroupConsiderationBase. The port has no RTTI, so this
        // answers null and GroupConsiderationBase overrides it to answer itself.
        virtual const GroupConsiderationBase* AsGroupConsiderationBase() const;

    private:
        // Backing fields of the auto-properties above.
        WeightFunctions::WeightValues _weights = WeightFunctions::WeightValues::Neutral;
        bool _isSelected = false;
        Options::OptionBase* _option = nullptr;
    };
}
