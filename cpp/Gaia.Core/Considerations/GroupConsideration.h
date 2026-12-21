#pragma once

#include <memory>
#include <string_view>
#include <vector>

#include "Considerations/BooleanOperator.h"
#include "Considerations/ConsiderationBase.h"
#include "Considerations/GroupConsiderationBase.h"
#include "Considerations/RankOperator.h"
#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::Considerations
{
    /// <summary>
    ///     A group that combines what it holds under its BooleanOperator and RankOperator, by default the way an option
    ///     combines its own considerations.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         Without it every consideration on an option sits in one flat list. With it a subset can be grouped, combined
    ///         under the group's BooleanOperator and RankOperator, and reported as a single consideration. With neither
    ///         attribute the group combines as the option does, so its totals are the ones the same considerations give
    ///         written flat.
    ///     </para>
    ///     <para>
    ///         A Tuning reports a multiplier of 1 unless it is written with another. Inside an Or group one that allows
    ///         makes the group allow the option on every cycle, and one that vetoes is left out and changes nothing. As the
    ///         one consideration of a Not group a Tuning fixes the answer either way, one that allows making the group veto on
    ///         every cycle and one written with a multiplier of 0 making it allow. Loading logs a warning wherever a Tuning
    ///         fixes the answer.
    ///     </para>
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.6.2.4</seealso>
    class GroupConsideration final : public GroupConsiderationBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::AttributeDescription& BooleanOperatorAttribute();

        static const Factories::AttributeDescription& RankOperatorAttribute();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

        // Internal to the library.
        /// <summary>Creates a group that holds nothing until a configuration loads.</summary>
        GroupConsideration();

        // Internal to the library.
        /// <summary>Creates a group that holds the given considerations.</summary>
        /// <remarks>Port: the group owns the considerations from here on.</remarks>
        explicit GroupConsideration(std::vector<std::unique_ptr<ConsiderationBase>> considerations);

        /// <summary>
        ///     Which of the considerations this one holds must allow its option, loaded from the BooleanOperator attribute.
        ///     Defaults to And.
        /// </summary>
        Considerations::BooleanOperator GetBooleanOperator() const;

        // Internal to the library.
        /// <summary>
        ///     Which of the considerations this one holds must allow its option, loaded from the BooleanOperator attribute.
        ///     Defaults to And.
        /// </summary>
        void SetBooleanOperator(Considerations::BooleanOperator value);

        /// <summary>
        ///     How the ranks of the considerations this one holds combine, loaded from the RankOperator attribute. Defaults
        ///     to Max.
        /// </summary>
        Considerations::RankOperator GetRankOperator() const;

        // Internal to the library.
        /// <summary>
        ///     How the ranks of the considerations this one holds combine, loaded from the RankOperator attribute. Defaults
        ///     to Max.
        /// </summary>
        void SetRankOperator(Considerations::RankOperator value);

    protected:
        /// <inheritdoc />
        bool OnGroupInit(Factories::AiCreationData& creationData) override;

        /// <inheritdoc />
        /// <remarks>
        ///     Under And with Max this is the base's standard totals. Every other pairing walks the considerations by index,
        ///     so no enumerator is allocated.
        /// </remarks>
        WeightFunctions::WeightValues CombineWeights() override;

    private:
        /// <summary>True when any of the considerations held reports a multiplier above 0 this cycle.</summary>
        static bool AnyAllows(const std::vector<std::unique_ptr<ConsiderationBase>>& held);

        /// <summary>Combines a rank already read with the next one, under RankOperator.</summary>
        float CombineRanks(float combined, float rank) const;

        /// <summary>Reports a Not group that holds no consideration or more than one.</summary>
        void ReportNotHoldingOtherThanOne(const Factories::AiCreationData& creationData) const;

        /// <summary>Warns when a Tuning held under Or or Not fixes the group's answer on every cycle.</summary>
        /// <remarks>
        ///     Under Or a Tuning that vetoes is left out, so it fixes nothing. Under Not the one Tuning fixes the answer
        ///     either way, and the group does the opposite of what the Tuning does.
        /// </remarks>
        void WarnWhenATuningFixesTheAnswer(const Factories::AiCreationData& creationData) const;

        // Backing fields of the auto-properties above.
        Considerations::BooleanOperator _booleanOperator = Considerations::BooleanOperator::And;
        Considerations::RankOperator _rankOperator = Considerations::RankOperator::Max;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
