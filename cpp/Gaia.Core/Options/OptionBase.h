#pragma once

#include <memory>
#include <vector>

#include "Actions/ActionBase.h"
#include "Considerations/ConsiderationBase.h"
#include "Considerations/ConsiderationSet.h"
#include "Factories/AttributeDescription.h"
#include "Factories/IAiComponent.h"
#include "Strings/AiString.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::Options
{
    /// <summary>
    ///     One thing an AI could choose to do, pairing the considerations that score it with the actions that run if it
    ///     is chosen.
    /// </summary>
    /// <seealso>"Modular AI", Section 8.3.1, Listing 8.11</seealso>
    class OptionBase : public Factories::IAiComponent
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

    public:
        /// <summary>Describes the Name attribute Init reads by on every option, for a derived option's description to add.</summary>
        /// <remarks>
        ///     Public so that a game's own option adds this to its description rather than describing the Name attribute
        ///     again.
        /// </remarks>
        static const Factories::AttributeDescription& NameAttribute();

    private:
        // Port: the option owns its actions, and its consideration set owns its considerations.
        std::vector<std::unique_ptr<Actions::ActionBase>> _actions;
        Considerations::ConsiderationSet _considerations;

    protected:
        /// <summary>
        ///     Attaches the consideration set to this option. The set passes the option along to each consideration as it is
        ///     added, so a consideration that needs to look at its own option can.
        /// </summary>
        OptionBase();

    public:
        // Port only: the virtual destructor, since a reasoner owns its options through this base.
        virtual ~OptionBase();

        // Port only: the deleted copy, since the set the option holds is attached to this option by address.
        OptionBase(const OptionBase&) = delete;
        OptionBase& operator=(const OptionBase&) = delete;

        /// <summary>What this option is called, which is how a reasoner names it when it reports a decision.</summary>
        Strings::AiString GetName() const;

        // Internal to the library, and protected to a game's derived class.
        /// <summary>What this option is called, which is how a reasoner names it when it reports a decision.</summary>
        void SetName(Strings::AiString value);

        /// <summary>True while this option is the one its reasoner has selected.</summary>
        bool IsSelected() const;

    private:
        /// <summary>True while this option is the one its reasoner has selected.</summary>
        void SetIsSelected(bool value);

    public:
        /// <summary>
        ///     The weight the reasoner acts on, which is what the considerations added up to, or 0 if the option fell short
        ///     of either ScreeningRank or ScreeningWeight.
        /// </summary>
        float GetWeight() const;

        /// <summary>The highest rank the considerations reported.</summary>
        float GetRank() const;

        /// <summary>
        ///     True if this option can be selected, which is whenever its Weight is above 0. An option that can be selected
        ///     this cycle is eligible, or a candidate, and a vetoed option is neither.
        /// </summary>
        bool IsValid() const;

        /// <summary>
        ///     The weight this option must reach to survive, set by <see cref="DualUtilityReasoner" /> from the best weight
        ///     it found among the options at the highest rank, scaled by the reasoner's
        ///     <see cref="DualUtilityReasoner.WeightScreeningFactor" />.
        /// </summary>
        float GetScreeningWeight() const;

        // Internal to the library.
        /// <summary>
        ///     The weight this option must reach to survive, set by <see cref="DualUtilityReasoner" /> from the best weight
        ///     it found among the options at the highest rank, scaled by the reasoner's
        ///     <see cref="DualUtilityReasoner.WeightScreeningFactor" />.
        /// </summary>
        void SetScreeningWeight(float value);

        /// <summary>
        ///     The rank this option must reach to survive, set by <see cref="DualUtilityReasoner" /> from the best rank it
        ///     found among its valid options.
        /// </summary>
        /// <remarks>
        ///     Holds <see cref="WeightValues.NoRank" />, which every rank meets, until the reasoner sets it, and Calculate
        ///     puts it back, so an option passes on rank in any cycle where no threshold has been set.
        /// </remarks>
        float GetScreeningRank() const;

        // Internal to the library.
        /// <summary>
        ///     The rank this option must reach to survive, set by <see cref="DualUtilityReasoner" /> from the best rank it
        ///     found among its valid options.
        /// </summary>
        void SetScreeningRank(float value);

        // Internal to the library.
        /// <summary>
        ///     True when the considerations' rank meets ScreeningRank and their weight meets ScreeningWeight, so under a
        ///     reasoner that sets neither threshold it is false only for a weight below 0.
        /// </summary>
        /// <remarks>
        ///     An option below either ScreeningRank or ScreeningWeight reports a Weight of 0 rather than being taken out of a
        ///     list, which is how a reasoner narrows its options without building a subset. <see cref="DualUtilityReasoner" /> is
        ///     the only reasoner that sets these thresholds. Under any other reasoner they stay where Calculate puts them, no rank
        ///     and a weight of 0, so an option there fails screening only when its weight before screening is below 0.
        /// </remarks>
        bool PassesScreening() const;

        // Internal to the library.
        /// <summary>
        ///     The considerations' combined weight before screening, which is what a decision record reports so a screened
        ///     option still shows what it weighed.
        /// </summary>
        float GetWeightBeforeScreening() const;

        /// <summary>
        ///     The considerations that score this option, in the order they were added, including the default
        ///     TuningConsideration loading adds to an option that writes none.
        /// </summary>
        /// <remarks>
        ///     <para>
        ///         The <see cref="ConsiderationSet" /> that holds them is an implementation detail of the option, so this is
        ///         where a reader reaches them. An option whose element writes no Tuning consideration gains the default one at
        ///         load, which has no element, so its list holds one more entry than the element has Consideration children. An
        ///         option assembled in code gains the default when its reasoner is enabled.
        ///     </para>
        ///     <para>
        ///         A loop over this list allocates nothing, whether by index or by a range for, so a host that reads it every
        ///         tick may use either.
        ///     </para>
        /// </remarks>
        const std::vector<std::unique_ptr<Considerations::ConsiderationBase>>& GetConsiderations() const;

        /// <summary>The actions that run while this option is selected, in the order they were added.</summary>
        /// <remarks>
        ///     A loop over this list allocates nothing, whether by index or by a range for, so a host that reads it every tick
        ///     may use either.
        /// </remarks>
        const std::vector<std::unique_ptr<Actions::ActionBase>>& GetActions() const;

        /// <summary>True once every action on this option reports that it is done.</summary>
        bool IsDone() const;

        /// <summary>Loads this option's configuration from the creation data's node.</summary>
        /// <returns>True when the configuration loaded. False after reporting what went wrong.</returns>
        // Port: final, since the C# implements the interface with a member no derived option overrides.
        bool Init(Factories::AiCreationData& creationData) final;

    protected:
        /// <summary>Loads the derived option's own configuration.</summary>
        /// <returns>True when the configuration loaded. False after reporting what went wrong.</returns>
        virtual bool OnInit(Factories::AiCreationData& creationData) = 0;

    public:
        /// <summary>Adds a consideration to the set that scores this option.</summary>
        /// <remarks>Port: the option owns the consideration from here on.</remarks>
        void AddConsideration(std::unique_ptr<Considerations::ConsiderationBase> consideration);

        /// <summary>Adds an action that runs while this option is selected.</summary>
        /// <remarks>Port: the option owns the action from here on.</remarks>
        void AddAction(std::unique_ptr<Actions::ActionBase> action);

        // Internal to the library.
        /// <summary>Adds a default <see cref="TuningConsideration" /> if the option holds none.</summary>
        /// <remarks>
        ///     <para>
        ///         The default is <see cref="TuningConsideration.Default" />, an addend of 1 and a multiplier of 1. An option
        ///         whose other considerations only multiply would otherwise sum its addends to 0, leaving a weight of 0, and could
        ///         never be selected.
        ///     </para>
        ///     <para>
        ///         A loaded option gets this from Init once its configuration is complete. An option assembled in code never
        ///         runs Init, so <see cref="ReasonerBase.Enable" /> calls this on every option the reasoner holds, by which point
        ///         the assembler has added the considerations it means the option to have.
        ///     </para>
        /// </remarks>
        void EnsureTuningConsideration();

    private:
        /// <summary>Warns when every consideration is a fixed tuning whose combined weight can never select the option.</summary>
        /// <remarks>
        ///     Only fixed values can be judged at load, since one dynamic consideration is enough to make the weight depend
        ///     on the world. A fixed weight of 0 or less fails <see cref="IsValid" /> every cycle, so under a reasoner that
        ///     selects by weight the option can never run. A designer can set such a weight on purpose as an off switch, and the
        ///     option still loads, with this one warning.
        /// </remarks>
        void WarnWhenFixedValuesCannotSelect(const Factories::AiCreationData& creationData);

    public:
        /// <summary>Recalculates what the considerations add up to.</summary>
        /// <remarks>
        ///     Also clears ScreeningWeight and ScreeningRank. They belong to the cycle that set them and Calculate should
        ///     only be called once per cycle.
        /// </remarks>
        void Calculate();

        /// <summary>Selects this option, which selects its considerations and actions. Does nothing if IsSelected.</summary>
        void Select();

        /// <summary>Deselects this option, which deselects its considerations and actions. Does nothing unless IsSelected.</summary>
        void Deselect();

        /// <summary>Calls Update on every action, once per cycle while this option is selected.</summary>
        void Update();

    private:
        // Backing fields of the auto-properties above.
        Strings::AiString _name = Strings::AiString::Empty;
        bool _isSelected = false;
        float _screeningWeight = 0.0f;
        float _screeningRank = WeightFunctions::WeightValues::NoRank;
    };
}
