#include <doctest.h>

#include <Considerations/ConsiderationBase.h>
#include <Considerations/GroupConsideration.h>
#include <Considerations/TuningConsideration.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordingGroupConsideration.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Options/ConsiderationAndActionOption.h>
#include <Reasoners/DualUtilityReasoner.h>
#include <Strings/AiString.h>
#include <WeightFunctions/WeightValues.h>

#include <memory>

namespace Gaia::Core::Tests::Options
{
    using namespace Gaia::Core::Options;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Considerations::GroupConsideration;
    using Gaia::Core::Considerations::TuningConsideration;
    using Gaia::Core::Reasoners::DualUtilityReasoner;
    using Gaia::Core::Strings::AiString;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::MakeOwnedList;
    using Helpers::RecordingGroupConsideration;
    using Helpers::RecordingLogSink;

    /// <summary>Covers <see cref="ConsiderationAndActionOption" />, how the standard option loads its children.</summary>
    class ConsiderationAndActionOptionSpec
    {
    public:
        ConsiderationAndActionOptionSpec()
        {
            BuildSink();
        }

        void BuildSink()
        {
            _logSink = std::make_unique<RecordingLogSink>();
        }

    protected:
        std::unique_ptr<RecordingLogSink> _logSink;
    };

    TEST_SUITE("ConsiderationAndActionOptionSpec")
    {
        TEST_CASE_FIXTURE(ConsiderationAndActionOptionSpec, "AssemblesInCodeWithANameAndADefaultTuning")
        {
            AiString patrolName = "Patrol";

            auto ownedAssembled = std::make_unique<ConsiderationAndActionOption>(patrolName);
            ConsiderationAndActionOption& assembled = *ownedAssembled;

            // An assembled option gets its default tuning consideration from its reasoner at enable.
            // Port: a DualUtilityReasoner stands in for the C#'s RuleBasedReasoner, which is not in the pilot. Both take
            // Enable from ReasonerBase, which is what supplies the default.
            DualUtilityReasoner reasoner;
            reasoner.AddOption(std::move(ownedAssembled));
            reasoner.Enable();

            assembled.Calculate();

            CHECK(assembled.GetName() == patrolName);
            CHECK_MESSAGE(assembled.GetWeight() == 1.0f, "the default tuning is what makes a bare option selectable");
        }

        TEST_CASE_FIXTURE(ConsiderationAndActionOptionSpec, "CountsATuningInAGroupBuiltInCode")
        {
            // The group's constructor fills it before AddConsideration hands it to the option, which is when the option's
            // set records whether the group holds a Tuning.
            AiString patrolName = "Patrol";
            WeightValues tunedWeights(5.0f, 1.0f, WeightValues::NoRank);
            auto tuning = std::make_unique<TuningConsideration>(tunedWeights);
            auto group = std::make_unique<GroupConsideration>(MakeOwnedList<ConsiderationBase>(std::move(tuning)));

            auto ownedAssembled = std::make_unique<ConsiderationAndActionOption>(patrolName);
            ConsiderationAndActionOption& assembled = *ownedAssembled;
            assembled.AddConsideration(std::move(group));

            // Port: a DualUtilityReasoner stands in for the C#'s RuleBasedReasoner, which is not in this slice. Both take
            // Enable from ReasonerBase, which is what supplies the default.
            DualUtilityReasoner reasoner;
            reasoner.AddOption(std::move(ownedAssembled));
            reasoner.Enable();

            assembled.Calculate();

            CHECK_MESSAGE(assembled.GetWeight() == 5.0f, "a default tuning beside the group would make it 6");
        }

        TEST_CASE_FIXTURE(ConsiderationAndActionOptionSpec, "CountsATuningInsideAGroupAGameDerives")
        {
            // The group derives the group base and answers with Totals, so it reports the Tuning's values unchanged, and
            // the option's weight tells whether a default Tuning was added beside it.
            AiString patrolName = "Patrol";
            WeightValues tunedWeights(5.0f, 1.0f, WeightValues::NoRank);
            auto tuning = std::make_unique<TuningConsideration>(tunedWeights);
            auto group =
                std::make_unique<RecordingGroupConsideration>(MakeOwnedList<ConsiderationBase>(std::move(tuning)));

            auto ownedAssembled = std::make_unique<ConsiderationAndActionOption>(patrolName);
            ConsiderationAndActionOption& assembled = *ownedAssembled;
            assembled.AddConsideration(std::move(group));

            // Port: a DualUtilityReasoner stands in for the C#'s RuleBasedReasoner, which is not in this slice. Both take
            // Enable from ReasonerBase, which is what supplies the default.
            DualUtilityReasoner reasoner;
            reasoner.AddOption(std::move(ownedAssembled));
            reasoner.Enable();

            assembled.Calculate();

            CHECK_MESSAGE(assembled.GetWeight() == 5.0f, "a default tuning beside the game's group would make it 6");
        }

        // Skipped: LoadsItsConsiderationsAndActions, which covers only Init, loading from a file.

        // Skipped: ScoresThroughTheDefaultTuningWhenNoneIsConfigured, which covers only Init, loading from a file.

        // Skipped: CountsATuningInsideAGroupAsItsOwn, which covers only Init, loading from a file.

        // Skipped: CountsATuningTwoGroupsDeep, which covers only Init, loading from a file.

        // Skipped: AddsTheDefaultBesideAnEmptyGroup, which covers only Init, loading from a file.

        // Skipped: AddsTheDefaultBesideAGroupThatHoldsNoTuning, which covers only Init, loading from a file.

        // Skipped: RefusesANodeWithNoName, which covers only Init, loading from a file.

        // Skipped: RefusesElementsItDoesNotTake, which covers only the factory, loading from a file.

        // Skipped: WarnsWhenItsFixedValuesCanNeverSelectIt, which covers only Init, loading from a file.

        // Skipped: LoadsAGroupedVetoWithNoWarning, which covers only Init, loading from a file.
    }
}
