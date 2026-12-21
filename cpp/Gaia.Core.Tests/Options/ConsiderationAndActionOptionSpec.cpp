#include <doctest.h>

#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Options/ConsiderationAndActionOption.h>
#include <Reasoners/DualUtilityReasoner.h>
#include <Strings/AiString.h>

#include <memory>

namespace Gaia::Core::Tests::Options
{
    using namespace Gaia::Core::Options;
    using Gaia::Core::Reasoners::DualUtilityReasoner;
    using Gaia::Core::Strings::AiString;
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

        // Skipped: CountsATuningInAGroupBuiltInCode, which covers only GroupConsideration, not in the pilot.

        // Skipped: CountsATuningInsideAGroupAGameDerives, which covers only GroupConsiderationBase, not in the pilot.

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
