#include <doctest.h>

#include <Considerations/BooleanOperator.h>
#include <Considerations/ConsiderationBase.h>
#include <Considerations/GroupConsideration.h>
#include <Considerations/RankOperator.h>
#include <Considerations/TuningConsideration.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubConsideration.h>
#include <WeightFunctions/WeightValues.h>

#include <memory>
#include <vector>

namespace Gaia::Core::Tests::Considerations
{
    using namespace Gaia::Core::Considerations;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::MakeOwnedList;
    using Helpers::RecordingLogSink;
    using Helpers::StubConsideration;

    /// <summary>
    ///     Covers how a <see cref="GroupConsideration" /> combines what it groups under each operator, loads its
    ///     operators, passes the lifecycle down and reports the considerations it groups.
    /// </summary>
    /// <remarks>
    ///     The grouped considerations are stubs, so combining is asserted on values set by hand, and selection is
    ///     observed through the <see cref="ConsiderationBase.IsSelected" /> every consideration carries. That an option handed
    ///     to the group reaches the considerations inside it is covered in <see cref="OptionBaseSpec" />.
    /// </remarks>
    class GroupConsiderationSpec
    {
    public:
        GroupConsiderationSpec()
        {
            BuildGroup();
        }

        void BuildGroup()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            WeightValues firstReport(2.0f, 0.5f, 1.0f);
            WeightValues secondReport(3.0f, 0.5f, 4.0f);

            auto firstInner = std::make_unique<StubConsideration>(firstReport);
            auto secondInner = std::make_unique<StubConsideration>(secondReport);
            _firstInner = firstInner.get();
            _secondInner = secondInner.get();

            _group = std::make_unique<GroupConsideration>(
                MakeOwnedList<ConsiderationBase>(std::move(firstInner), std::move(secondInner)));
        }

    protected:
        std::unique_ptr<RecordingLogSink> _logSink;

        // Port: the group owns the two stubs, and the fixture keeps a pointer to each to read and set it.
        StubConsideration* _firstInner = nullptr;
        StubConsideration* _secondInner = nullptr;

        std::unique_ptr<GroupConsideration> _group;

        /// <summary>Builds a group in code over the given considerations, its operators set as loading would set them.</summary>
        /// <remarks>Port: the group owns the considerations, and the caller owns the group.</remarks>
        static std::unique_ptr<GroupConsideration> GroupOf(
            BooleanOperator booleanOperator,
            RankOperator rankOperator,
            std::vector<std::unique_ptr<ConsiderationBase>> considerations = {})
        {
            auto group = std::make_unique<GroupConsideration>(std::move(considerations));
            group->SetBooleanOperator(booleanOperator);
            group->SetRankOperator(rankOperator);

            return group;
        }

        /// <summary>The three threats of a guard's Threatened option, each true or false as given.</summary>
        /// <remarks>
        ///     Each threat reports Neutral while its variable is true and Vetoed while it is false, as a BooleanVariable with
        ///     a False element that vetoes does.
        /// </remarks>
        static std::vector<std::unique_ptr<ConsiderationBase>> Threats(bool enemyVisible, bool heardShot, bool tookDamage)
        {
            return MakeOwnedList<ConsiderationBase>(Threat(enemyVisible), Threat(heardShot), Threat(tookDamage));
        }

        /// <summary>One threat, reporting Neutral while it holds and Vetoed while it does not.</summary>
        static std::unique_ptr<StubConsideration> Threat(bool holds)
        {
            return std::make_unique<StubConsideration>(holds ? WeightValues::Neutral : WeightValues::Vetoed);
        }
    };

    TEST_SUITE("GroupConsiderationSpec")
    {
        TEST_CASE_FIXTURE(GroupConsiderationSpec, "CombinesWhatItsGroupedConsiderationsReport")
        {
            // The addends are summed, the multipliers multiplied, and the highest rank taken.
            WeightValues combined(5.0f, 0.25f, 4.0f);

            _group->Calculate();

            CHECK(_group->GetWeights() == combined);
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "LetsOneGroupedConsiderationVetoTheWholeGroup")
        {
            _secondInner->Veto();

            _group->Calculate();

            CHECK(_group->GetWeights().GetMultiplier() == 0.0f);
            CHECK_MESSAGE(_group->GetWeights().GetAddend() == 2.0f, "the other consideration still reports through");
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "CombinesFreshValuesEveryCycle")
        {
            WeightValues raisedReport(7.0f, 0.5f, 1.0f);
            WeightValues recombined(10.0f, 0.25f, 4.0f);

            _group->Calculate();

            _firstInner->Set(raisedReport);

            _group->Calculate();

            CHECK(_group->GetWeights() == recombined);
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "ContributesNothingWithAnEmptyGroup")
        {
            GroupConsideration emptyGroup(MakeOwnedList<ConsiderationBase>());

            emptyGroup.Calculate();

            CHECK(emptyGroup.GetWeights() == WeightValues::Neutral);
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "PassesSelectionDownIntoTheGroup")
        {
            _group->Select();

            CHECK(_group->IsSelected() == true);
            CHECK(_firstInner->IsSelected() == true);
            CHECK(_secondInner->IsSelected() == true);
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "PassesDeselectionDownIntoTheGroup")
        {
            _group->Select();
            _group->Deselect();

            CHECK(_group->IsSelected() == false);
            CHECK(_firstInner->IsSelected() == false);
            CHECK(_secondInner->IsSelected() == false);
        }

        // Pending loading: LoadsItsNestedConsiderations.

        // Pending loading: RefusesAGroupHoldingAConsiderationThatFailsToLoad.

        // Pending loading: ReportsTheConsiderationsItGroupsInTheOrderTheyWereLoaded.

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "AllowsTheOptionUnderOrWhenOneConsiderationAllowsIt")
        {
            std::unique_ptr<GroupConsideration> threatened =
                GroupOf(BooleanOperator::Or, RankOperator::Max, Threats(true, false, false));

            threatened->Calculate();

            CHECK_MESSAGE(threatened->GetWeights().GetMultiplier() == 1.0f, "one threat that holds is enough under Or");
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "LeavesOutAVetoingConsiderationWholeUnderOr")
        {
            auto enemyVisible = std::make_unique<StubConsideration>(WeightValues(2.0f, 1.0f, 1.0f));
            auto heardShot = std::make_unique<StubConsideration>(WeightValues(3.0f, 0.0f, 5.0f));
            auto tookDamage = std::make_unique<StubConsideration>(WeightValues(4.0f, 0.0f, 6.0f));
            std::unique_ptr<GroupConsideration> threatened =
                GroupOf(BooleanOperator::Or, RankOperator::Max,
                        MakeOwnedList<ConsiderationBase>(std::move(enemyVisible), std::move(heardShot),
                                                         std::move(tookDamage)));

            threatened->Calculate();

            CHECK_MESSAGE(threatened->GetWeights() == WeightValues(2.0f, 1.0f, 1.0f),
                          "the two that veto take their addends and ranks out with their multipliers");
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "TakesTheHighestMultiplierOfTheConsiderationsThatAllowUnderOr")
        {
            // Port: the C# method's body, run once for each of its [TestCase] rows below. No row reads the fixture.
            auto test = [](float firstMultiplier, float secondMultiplier, float highest)
            {
                CAPTURE(firstMultiplier);
                CAPTURE(secondMultiplier);
                CAPTURE(highest);

                auto first = std::make_unique<StubConsideration>(WeightValues(2.0f, firstMultiplier, 1.0f));
                auto second = std::make_unique<StubConsideration>(WeightValues(3.0f, secondMultiplier, 4.0f));
                auto vetoing = std::make_unique<StubConsideration>(WeightValues(5.0f, 0.0f, 7.0f));
                std::unique_ptr<GroupConsideration> group =
                    GroupOf(BooleanOperator::Or, RankOperator::Max,
                            MakeOwnedList<ConsiderationBase>(std::move(first), std::move(second), std::move(vetoing)));

                group->Calculate();

                CHECK(group->GetWeights().GetMultiplier() == highest);
            };

            test(0.5f, 0.5f, 0.5f);
            test(2.0f, 0.5f, 2.0f);
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "VetoesUnderOrWhenEveryConsiderationVetoes")
        {
            auto first = std::make_unique<StubConsideration>(WeightValues(2.0f, 0.0f, 1.0f));
            auto second = std::make_unique<StubConsideration>(WeightValues(3.0f, 0.0f, 4.0f));
            std::unique_ptr<GroupConsideration> group =
                GroupOf(BooleanOperator::Or, RankOperator::Max,
                        MakeOwnedList<ConsiderationBase>(std::move(first), std::move(second)));

            group->Calculate();

            CHECK_MESSAGE(group->GetWeights() == WeightValues(5.0f, 0.0f, 4.0f),
                          "with nothing left to leave out, the group reports the standard totals");
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "AllowsTheOptionUnderNotWhenNoConsiderationAllowsIt")
        {
            std::unique_ptr<GroupConsideration> anyThreat =
                GroupOf(BooleanOperator::Or, RankOperator::Max, Threats(false, false, false));
            std::unique_ptr<GroupConsideration> calm =
                GroupOf(BooleanOperator::Not, RankOperator::Max, MakeOwnedList<ConsiderationBase>(std::move(anyThreat)));

            calm->Calculate();

            CHECK(calm->GetWeights().GetMultiplier() == 1.0f);
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "InvertsAHeldGroupAsAWholeUnderNot")
        {
            // Port: the C# method's body, run once for each of its [TestCase] rows below. No row reads the fixture.
            auto test = [](BooleanOperator inner, float turned)
            {
                CAPTURE(ToString(inner));
                CAPTURE(turned);

                std::unique_ptr<GroupConsideration> threats = GroupOf(inner, RankOperator::Max, Threats(true, false, false));
                std::unique_ptr<GroupConsideration> group =
                    GroupOf(BooleanOperator::Not, RankOperator::Max, MakeOwnedList<ConsiderationBase>(std::move(threats)));

                group->Calculate();

                CHECK(group->GetWeights().GetMultiplier() == turned);
            };

            test(BooleanOperator::Or, 0.0f);
            test(BooleanOperator::And, 1.0f);
        }

        // Pending loading: RefusesANotGroupThatHoldsOtherThanOneConsideration.

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "VetoesUnderNotWhenAConsiderationOnlyWeakensTheOption")
        {
            auto weakening = std::make_unique<StubConsideration>(WeightValues(0.0f, 0.5f, WeightValues::NoRank));
            std::unique_ptr<GroupConsideration> group =
                GroupOf(BooleanOperator::Not, RankOperator::Max, MakeOwnedList<ConsiderationBase>(std::move(weakening)));

            group->Calculate();

            CHECK_MESSAGE(group->GetWeights().GetMultiplier() == 0.0f,
                          "a multiplier above 0 allows, so Not turns it to a veto");
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "ChangesOnlyTheMultiplierUnderNot")
        {
            auto vetoing = std::make_unique<StubConsideration>(WeightValues(2.0f, 0.0f, 1.0f));
            std::unique_ptr<GroupConsideration> group =
                GroupOf(BooleanOperator::Not, RankOperator::Max, MakeOwnedList<ConsiderationBase>(std::move(vetoing)));

            group->Calculate();

            CHECK_MESSAGE(group->GetWeights() == WeightValues(2.0f, 1.0f, 1.0f), "the addend and rank pass through");
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "CountsAHeldTuningAsAllowingUnderOr")
        {
            auto vetoing = std::make_unique<StubConsideration>(WeightValues(3.0f, 0.0f, WeightValues::NoRank));
            std::unique_ptr<GroupConsideration> group =
                GroupOf(BooleanOperator::Or, RankOperator::Max,
                        MakeOwnedList<ConsiderationBase>(std::make_unique<TuningConsideration>(), std::move(vetoing)));

            group->Calculate();

            CHECK_MESSAGE(group->GetWeights() == WeightValues(1.0f, 1.0f, WeightValues::NoRank),
                          "the Tuning's multiplier of 1 allows, so the vetoing stub is left out");
        }

        // Pending loading: WarnsWhenAHeldTuningFixesTheGroupsAnswer.

        // Pending loading: DrawsNoWarningFromAHeldTuningThatVetoes.

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "ContributesNothingWithAnEmptyGroupUnderEveryOperator")
        {
            // Port: the C# method's body, run once for each of its [TestCase] rows below. No row reads the fixture.
            auto test = [](BooleanOperator booleanOperator, RankOperator rankOperator)
            {
                CAPTURE(ToString(booleanOperator));
                CAPTURE(ToString(rankOperator));

                std::unique_ptr<GroupConsideration> emptyGroup = GroupOf(booleanOperator, rankOperator);

                emptyGroup->Calculate();

                CHECK(emptyGroup->GetWeights() == WeightValues::Neutral);
            };

            test(BooleanOperator::Or, RankOperator::Max);
            test(BooleanOperator::And, RankOperator::Min);
            test(BooleanOperator::And, RankOperator::Sum);
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "TakesTheLowestRankUnderMin")
        {
            // Port: the fixture's two stubs belong to _group, and a consideration has one owner, so this group holds two
            // stubs of its own that report what the fixture's report.
            std::unique_ptr<GroupConsideration> group =
                GroupOf(BooleanOperator::And, RankOperator::Min,
                        MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(_firstInner->GetWeights()),
                                                         std::make_unique<StubConsideration>(_secondInner->GetWeights()),
                                                         std::make_unique<StubConsideration>(WeightValues::Neutral)));

            group->Calculate();

            CHECK_MESSAGE(group->GetWeights().GetRank() == 1.0f, "the consideration with no rank is left out");
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "AddsTheRanksUnderSum")
        {
            // Port: the fixture's two stubs belong to _group, and a consideration has one owner, so this group holds two
            // stubs of its own that report what the fixture's report.
            std::unique_ptr<GroupConsideration> group =
                GroupOf(BooleanOperator::And, RankOperator::Sum,
                        MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(_firstInner->GetWeights()),
                                                         std::make_unique<StubConsideration>(_secondInner->GetWeights()),
                                                         std::make_unique<StubConsideration>(WeightValues::Neutral)));

            group->Calculate();

            CHECK_MESSAGE(group->GetWeights().GetRank() == 5.0f, "the consideration with no rank is left out");
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "ReportsNoRankUnderSumWhenNoConsiderationHasOne")
        {
            std::unique_ptr<GroupConsideration> group =
                GroupOf(BooleanOperator::And, RankOperator::Sum,
                        MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral),
                                                         std::make_unique<StubConsideration>(WeightValues::Neutral)));

            group->Calculate();

            CHECK(group->GetWeights().GetRank() == WeightValues::NoRank);
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "AddsOnlyTheRanksOfTheConsiderationsThatAllowUnderOr")
        {
            // Port: the fixture's two stubs belong to _group, and a consideration has one owner, so this group holds two
            // stubs of its own that report what the fixture's report.
            auto vetoing = std::make_unique<StubConsideration>(WeightValues(5.0f, 0.0f, 7.0f));
            std::unique_ptr<GroupConsideration> group =
                GroupOf(BooleanOperator::Or, RankOperator::Sum,
                        MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(_firstInner->GetWeights()),
                                                         std::make_unique<StubConsideration>(_secondInner->GetWeights()),
                                                         std::move(vetoing)));

            group->Calculate();

            CHECK_MESSAGE(group->GetWeights().GetRank() == 5.0f, "the vetoing consideration's rank of 7 is left out");
        }

        // Pending loading: TakesTheDefaultOperatorsWhenTheFileNamesNeither.

        // Pending loading: LoadsEachBooleanOperatorInAnyCasing.

        // Pending loading: LoadsEachRankOperatorInAnyCasing.

        // Pending loading: RefusesABooleanOperatorThatNamesNoOperator.

        // Pending loading: RefusesARankOperatorThatNamesNoOperator.

        // Pending loading: LoadsAnOrGroupThroughTheFactory.
    }
}
