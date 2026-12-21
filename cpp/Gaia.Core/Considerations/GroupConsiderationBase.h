#pragma once

#include <memory>
#include <vector>

#include "Considerations/ConsiderationBase.h"
#include "Considerations/ConsiderationSet.h"
#include "Factories/SlotDescription.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::Options
{
    class OptionBase;
}

namespace Gaia::Core::Considerations
{
    /// <summary>A consideration that holds considerations of its own and reports their combined values as one.</summary>
    /// <remarks>
    ///     <para>
    ///         The base loads the considerations a group holds, passes its option and its selection on to them, and
    ///         calculates each of them every cycle before it asks CombineWeights how their values become the group's. A
    ///         derived group answers that one question, and may read attributes of its own in OnGroupInit. The hooks the base
    ///         forwards are sealed, so no derived group can leave one out.
    ///     </para>
    ///     <para>
    ///         Every child element is loaded as a consideration, so a derived group's description adds ConsiderationSlot and
    ///         no other slot. A Tuning consideration inside any group counts as its option's, so the option is given no
    ///         default beside it.
    ///     </para>
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.6.2.4</seealso>
    class GroupConsiderationBase : public ConsiderationBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

    public:
        /// <summary>Describes the Consideration children a group holds, for a derived group's description to add.</summary>
        /// <remarks>
        ///     Public so that a group a game writes adds the piece its base reads rather than restating the element name in a
        ///     description of its own.
        /// </remarks>
        static const Factories::SlotDescription& ConsiderationSlot();

    private:
        ConsiderationSet _set;

    protected:
        /// <summary>Creates a group that holds nothing until a configuration loads.</summary>
        GroupConsiderationBase();

        /// <summary>Creates a group that holds the given considerations.</summary>
        /// <remarks>Port: the group owns the considerations from here on.</remarks>
        explicit GroupConsiderationBase(std::vector<std::unique_ptr<ConsiderationBase>> considerations);

    public:
        /// <summary>The considerations this group holds, in the order they were added.</summary>
        /// <remarks>
        ///     A rule in CombineWeights may read them every cycle. A loop over this list allocates nothing, whether by index
        ///     or by a range for, so a group or a host that reads it every cycle may use either.
        /// </remarks>
        const std::vector<std::unique_ptr<ConsiderationBase>>& GetConsiderations() const;

        // Internal to the library.
        /// <summary>True if a <see cref="TuningConsideration" /> is among the considerations this group holds, at any depth.</summary>
        bool HasTuning() const;

    protected:
        /// <summary>
        ///     What the considerations this group holds reported this cycle under the library's standard rule, their addends
        ///     summed, their multipliers multiplied and the highest of their ranks.
        /// </summary>
        /// <remarks>
        ///     Calculate runs the group's set, which sums, multiplies and takes the highest as it walks the held
        ///     considerations, so the three stand ready before CombineWeights is asked, and a rule that starts from the standard
        ///     rule reads them here. The base itself never reads them, and the shipped group's whole rule is to report them.
        /// </remarks>
        WeightFunctions::WeightValues GetTotals() const;

        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) final;

        /// <summary>Loads the derived group's own configuration, once the considerations it holds are in.</summary>
        /// <remarks>The base reports true, so a group with nothing of its own to load leaves this alone.</remarks>
        /// <returns>True when the configuration loaded. False after reporting what went wrong.</returns>
        virtual bool OnGroupInit(Factories::AiCreationData& creationData);

        /// <inheritdoc />
        void OnAttach(Options::OptionBase& option) final;

    public:
        /// <inheritdoc />
        void Calculate() final;

    protected:
        /// <inheritdoc />
        void OnSelect() final;

        /// <inheritdoc />
        void OnDeselect() final;

        /// <summary>The group's values this cycle, from what the considerations it holds reported.</summary>
        /// <remarks>
        ///     Each consideration the group holds has already calculated this cycle when this is asked, so Considerations and
        ///     Totals read this cycle's values.
        /// </remarks>
        virtual WeightFunctions::WeightValues CombineWeights() = 0;

    public:
        // Internal to the library.
        // Port only: answers this group, standing in for the type test consideration is GroupConsiderationBase.
        const GroupConsiderationBase* AsGroupConsiderationBase() const final;
    };
}
