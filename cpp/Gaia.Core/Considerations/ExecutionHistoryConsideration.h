#pragma once

#include <memory>
#include <string_view>

#include "Considerations/ConsiderationBase.h"
#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Factories/SlotDescription.h"
#include "Services/Time/ITimeSource.h"
#include "Services/Time/Seconds.h"
#include "Services/Time/SystemTimeSource.h"
#include "WeightFunctions/WeightFunctionBase.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::Considerations
{
    /// <summary>
    ///     A consideration that reports different values depending on whether its option is running now, has finished,
    ///     has run before, or has never run.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         The finished case is how an option ends itself. A <see cref="Reasoners.RuleBasedReasoner" /> or
    ///         <see cref="Reasoners.DualUtilityReasoner" /> takes no notice of an option's <see cref="OptionBase.IsDone" />,
    ///         and only a <see cref="Reasoners.SequenceReasoner" /> advances on it. Under the other two a done option stays
    ///         selected until a consideration reports <see cref="WeightValues.Vetoed" /> or the reasoner selects another
    ///         option or none. An option that should stop at that point configures a FinishedWeightFunction that vetoes, and
    ///         an option with none keeps running. Once vetoed the option is deselected and the cooldown, if any, starts.
    ///     </para>
    ///     <para>
    ///         The elapsed time functions gate eligibility rather than schedule runs. A cooldown that has passed makes the
    ///         option selectable again and nothing more, so no runs are owed however much time goes by before the reasoner
    ///         next evaluates the option.
    ///     </para>
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.2</seealso>
    class ExecutionHistoryConsideration final : public ConsiderationBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::AttributeDescription& RankRetentionFactorAttribute();

        static const Factories::SlotDescription& WhileRunningSlot();
        static const Factories::SlotDescription& FinishedSlot();
        static const Factories::SlotDescription& NeverRunSlot();
        static const Factories::SlotDescription& SinceLastRunSlot();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

    private:
        /// <summary>The time the option was most recently deselected, meaningful once _hasRun is true.</summary>
        Services::Time::Seconds _deselectedTime;

        /// <summary>True once the option has run at least once, which separates never run from ran before.</summary>
        bool _hasRun = false;

        /// <summary>The time the option was most recently selected.</summary>
        Services::Time::Seconds _selectedTime;

        // Port only: the source TimeSource starts at, which the C# makes with new. The consideration owns it.
        Services::Time::SystemTimeSource _defaultTimeSource;

    public:
        // Internal to the library.
        /// <summary>Creates a consideration that a configuration fills.</summary>
        ExecutionHistoryConsideration();

        /// <summary>Where the consideration reads the current time from.</summary>
        Services::Time::ITimeSource& GetTimeSource() const;

        // Internal to the library.
        /// <summary>Where the consideration reads the current time from.</summary>
        /// <remarks>
        ///     Port: the source is the game's, which it keeps alive longer than the consideration, or the one Init sets from the
        ///     creation data, whose default lives while a copy of that creation data, or the brain loaded with it, lives.
        /// </remarks>
        void SetTimeSource(Services::Time::ITimeSource& value);

        /// <summary>The rank the option had when it was most recently selected.</summary>
        /// <remarks>Retention needs this rank, so OnSelect reads Option.Rank and keeps it here.</remarks>
        float GetRankWhenLastSelected() const;

    private:
        /// <summary>The rank the option had when it was most recently selected.</summary>
        void SetRankWhenLastSelected(float value);

    public:
        /// <summary>How much of RankWhenLastSelected is kept while Option's actions run, from 0 for none to 1 for all of it.</summary>
        /// <remarks>
        ///     <para>
        ///         None by default. All of it is the Commit pattern. Commit keeps the option's rank from falling below the one
        ///         it was selected with while its actions run, so under a <see cref="Reasoners.DualUtilityReasoner" /> no option
        ///         of a lower rank can take its place while this one stays eligible, however much that option weighs. A portion is
        ///         Inertia, enough to hold off near equals but not something far more important.
        ///     </para>
        ///     <para>
        ///         Retention applies while the option runs, until its <see cref="OptionBase.IsDone" /> is true and a
        ///         FinishedWeightFunction is configured. From then that function alone decides, since the point of retention is to
        ///         see the actions through.
        ///     </para>
        ///     <para>Only a positive rank is retained, since a portion of a negative rank would be higher than the rank itself.</para>
        ///     <para>
        ///         Loading refuses anything outside 0 to 1. A factor above 1 retains a rank the option never held, which holds
        ///         it against rivals up to that rank rather than against near equals, and a negative factor could only mean what 0
        ///         already means.
        ///     </para>
        /// </remarks>
        float GetRankRetentionFactor() const;

        // Internal to the library.
        /// <summary>How much of RankWhenLastSelected is kept while Option's actions run, from 0 for none to 1 for all of it.</summary>
        void SetRankRetentionFactor(float value);

        /// <summary>Converts the time since the option was selected, while its <see cref="OptionBase.IsDone" /> is false.</summary>
        WeightFunctions::WeightFunctionBase* GetWhileRunningWeightFunction() const;

        // Internal to the library.
        /// <summary>Converts the time since the option was selected, while its <see cref="OptionBase.IsDone" /> is false.</summary>
        /// <remarks>Port: the consideration owns the function, and frees the one it held before.</remarks>
        void SetWhileRunningWeightFunction(std::unique_ptr<WeightFunctions::WeightFunctionBase> value);

        /// <summary>
        ///     Converts the time since the option was selected, once its <see cref="OptionBase.IsDone" /> is true. Falls back
        ///     to WhileRunningWeightFunction if this is null, so without a Finished element the option is weighed after it
        ///     finishes exactly as it was while running.
        /// </summary>
        WeightFunctions::WeightFunctionBase* GetFinishedWeightFunction() const;

        // Internal to the library.
        /// <summary>
        ///     Converts the time since the option was selected, once its <see cref="OptionBase.IsDone" /> is true. Falls back
        ///     to WhileRunningWeightFunction if this is null, so without a Finished element the option is weighed after it
        ///     finishes exactly as it was while running.
        /// </summary>
        /// <remarks>Port: the consideration owns the function, and frees the one it held before.</remarks>
        void SetFinishedWeightFunction(std::unique_ptr<WeightFunctions::WeightFunctionBase> value);

        /// <summary>Reports the values for an option that has not run yet.</summary>
        WeightFunctions::WeightFunctionBase* GetNeverRunWeightFunction() const;

        // Internal to the library.
        /// <summary>Reports the values for an option that has not run yet.</summary>
        /// <remarks>Port: the consideration owns the function, and frees the one it held before.</remarks>
        void SetNeverRunWeightFunction(std::unique_ptr<WeightFunctions::WeightFunctionBase> value);

        /// <summary>Converts the time since the option was deselected, once it has run and is no longer running.</summary>
        /// <remarks>
        ///     The time runs from the moment the option stopped rather than the moment it started, so a cooldown does not
        ///     shorten however long the option ran.
        /// </remarks>
        WeightFunctions::WeightFunctionBase* GetSinceLastRunWeightFunction() const;

        // Internal to the library.
        /// <summary>Converts the time since the option was deselected, once it has run and is no longer running.</summary>
        /// <remarks>Port: the consideration owns the function, and frees the one it held before.</remarks>
        void SetSinceLastRunWeightFunction(std::unique_ptr<WeightFunctions::WeightFunctionBase> value);

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

    public:
        /// <inheritdoc />
        void Calculate() override;

    protected:
        /// <inheritdoc />
        void OnSelect() override;

        /// <inheritdoc />
        void OnDeselect() override;

    private:
        /// <summary>
        ///     Raises the rank in weights to the retained portion of RankWhenLastSelected, when that portion is higher than
        ///     the rank the weight function reported.
        /// </summary>
        WeightFunctions::WeightValues RetainRank(WeightFunctions::WeightValues weights);

        /// <summary>
        ///     Hands the elapsed time to the weight function, or reports neutral values for a case whose weight function was
        ///     not configured.
        /// </summary>
        static WeightFunctions::WeightValues Convert(WeightFunctions::WeightFunctionBase* weightFunction,
                                                     Services::Time::Seconds elapsedTime);

        /// <summary>Describes and records one of the four role elements, each an optional weight function.</summary>
        // Port: takes the builder the StaticFields are making, since the static Builder cannot be read through
        // GetStaticFields while the StaticFields that hold it are still being made.
        static Factories::SlotDescription RoleSlot(Factories::DescriptionBuilder& builder, std::string_view spelling);

        /// <summary>Builds one of the four role weight functions from its role-named element.</summary>
        /// <remarks>The factory reads only the element's Type, so a role element is an ordinary weight function node.</remarks>
        static bool TryLoadRoleWeightFunction(
            Specifications::SpecificationNode& roleNode,
            Factories::AiCreationData& creationData,
            std::unique_ptr<WeightFunctions::WeightFunctionBase>& weightFunction);


        // Backing fields of the auto-properties above.
        Services::Time::ITimeSource* _timeSource = &_defaultTimeSource;
        float _rankWhenLastSelected = WeightFunctions::WeightValues::NoRank;
        float _rankRetentionFactor = 0.0f;
        std::unique_ptr<WeightFunctions::WeightFunctionBase> _whileRunningWeightFunction;
        std::unique_ptr<WeightFunctions::WeightFunctionBase> _finishedWeightFunction;
        std::unique_ptr<WeightFunctions::WeightFunctionBase> _neverRunWeightFunction;
        std::unique_ptr<WeightFunctions::WeightFunctionBase> _sinceLastRunWeightFunction;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
