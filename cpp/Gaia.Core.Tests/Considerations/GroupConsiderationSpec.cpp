#include <doctest.h>

#include <Considerations/BooleanOperator.h>
#include <Considerations/ConsiderationBase.h>
#include <Considerations/GroupConsideration.h>
#include <Considerations/RankOperator.h>
#include <Considerations/TuningConsideration.h>
#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubConsideration.h>
#include <Porting/Invariant.h>
#include <WeightFunctions/WeightValues.h>

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Considerations
{
    using namespace Gaia::Core::Considerations;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::LoadingSpecHelpers;
    using Helpers::MakeOwnedList;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;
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

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "LoadsItsNestedConsiderations")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"Group\">\n"
                                                 "    <Consideration Type=\"Tuning\" Addend=\"1\"/>\n"
                                                 "    <Consideration Type=\"Tuning\" Addend=\"2\" Rank=\"3\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            GroupConsideration loaded;

            CHECK(loaded.Init(creationData) == true);

            loaded.Calculate();

            CHECK_MESSAGE(loaded.GetWeights() == WeightValues(3.0f, 1.0f, 3.0f),
                          "the addends sum and the highest rank is taken");
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "RefusesAGroupHoldingAConsiderationThatFailsToLoad")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"Group\">\n"
                                                 "    <Consideration Type=\"Unregistered\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            GroupConsideration loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 2, the Consideration element's type Unregistered is not registered",
                  });
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "ReportsTheConsiderationsItGroupsInTheOrderTheyWereLoaded")
        {
            // Each child's addend is its place in the document, so the addends read back show the order the considerations
            // are reported in.
            constexpr std::string_view snippet = "<Consideration Type=\"Group\">\n"
                                                 "    <Consideration Type=\"Tuning\" Addend=\"1\"/>\n"
                                                 "    <Consideration Type=\"Tuning\" Addend=\"2\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            GroupConsideration loaded;

            CHECK(loaded.Init(creationData) == true);

            std::vector<float> addends;

            for (const std::unique_ptr<ConsiderationBase>& consideration : loaded.GetConsiderations())
            {
                addends.push_back(consideration->GetWeights().GetAddend());
            }

            CHECK(addends == std::vector<float>{1.0f, 2.0f});
        }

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

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "RefusesANotGroupThatHoldsOtherThanOneConsideration")
        {
            // Port: the C# method's body, run once for each of its [TestCase] rows below. Each row starts with
            // BuildGroup, as NUnit runs SetUp before each row.
            auto test = [this](int heldCount)
            {
                BuildGroup();
                CAPTURE(heldCount);

                // Port: string.Concat(Enumerable.Repeat(..., heldCount)) is the text appended heldCount times.
                std::string held;

                for (int repeat = 0; repeat < heldCount; repeat++)
                {
                    held += "<Consideration Type=\"Tuning\" Multiplier=\"0\"/>";
                }

                std::string snippet = "<Consideration Type=\"Group\" BooleanOperator=\"Not\">" + held + "</Consideration>";
                // Port: parsed holds the root and the factory set the creation data points at.
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
                AiCreationData& creationData = parsed.CreationData;

                GroupConsideration loaded;

                CHECK(loaded.Init(creationData) == false);
                CHECK(_logSink->GetEntries() ==
                      StringList{
                          "Error guard.xml Line 1, the Consideration element's BooleanOperator is Not and it holds " +
                              Gaia::Core::Porting::FormatInvariant(heldCount) +
                              " considerations, where a Not group holds exactly one consideration and several go inside an Or or And group",
                      });
            };

            test(0);
            test(2);
        }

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

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "WarnsWhenAHeldTuningFixesTheGroupsAnswer")
        {
            // Port: the C# method's body, run once for each of its [TestCase] rows below. Each row starts with
            // BuildGroup, as NUnit runs SetUp before each row.
            auto test = [this](std::string_view booleanOperator, std::string_view held, std::string_view does,
                               std::string_view outcome)
            {
                BuildGroup();
                CAPTURE(booleanOperator);
                CAPTURE(held);

                std::string snippet = "<Consideration Type=\"Group\" BooleanOperator=\"" + std::string(booleanOperator) +
                                      "\">" + std::string(held) + "</Consideration>";
                // Port: parsed holds the root and the factory set the creation data points at.
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
                AiCreationData& creationData = parsed.CreationData;

                GroupConsideration loaded;

                CHECK(loaded.Init(creationData) == true);
                CHECK(_logSink->GetEntries() ==
                      StringList{
                          "Warning guard.xml Line 1, the Consideration element's BooleanOperator is " +
                              std::string(booleanOperator) + " and it holds a Tuning that " + std::string(does) +
                              ", so it " + std::string(outcome) + " the option on every cycle",
                      });
            };

            test("Or", "<Consideration Type=\"Tuning\"/><Consideration Type=\"Tuning\" Multiplier=\"0\"/>", "allows",
                 "allows");
            test("Or", "<Consideration Type=\"Tuning\"/><Consideration Type=\"Tuning\"/>", "allows", "allows");
            test("Not", "<Consideration Type=\"Tuning\"/>", "allows", "vetoes");
            test("Not", "<Consideration Type=\"Tuning\" Multiplier=\"0\"/>", "vetoes", "allows");
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "DrawsNoWarningFromAHeldTuningThatVetoes")
        {
            // A Tuning written with a multiplier of 0 never allows, so under Or it is left out and fixes nothing. Under Not
            // the same Tuning makes the group allow on every cycle, and the test above holds that it warns.
            constexpr std::string_view snippet = "<Consideration Type=\"Group\" BooleanOperator=\"Or\">\n"
                                                 "    <Consideration Type=\"Tuning\" Multiplier=\"0\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            GroupConsideration loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(_logSink->GetEntries().empty());
        }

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

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "TakesTheDefaultOperatorsWhenTheFileNamesNeither")
        {
            // The held Tuning allows, so a warning given under the default operators would show in the log.
            constexpr std::string_view snippet = "<Consideration Type=\"Group\">\n"
                                                 "    <Consideration Type=\"Tuning\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            GroupConsideration loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetBooleanOperator() == BooleanOperator::And);
            CHECK(loaded.GetRankOperator() == RankOperator::Max);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "LoadsEachBooleanOperatorInAnyCasing")
        {
            // Port: the C# method's body, run once for each of its [TestCase] rows below. Each row starts with
            // BuildGroup, as NUnit runs SetUp before each row.
            auto test = [this](std::string_view text, BooleanOperator booleanOperator)
            {
                BuildGroup();
                CAPTURE(text);

                // The group holds one empty group, so a Not group loads and no Tuning draws a warning.
                std::string snippet = "<Consideration Type=\"Group\" BooleanOperator=\"" + std::string(text) + "\">\n"
                                      "    <Consideration Type=\"Group\"/>\n"
                                      "</Consideration>";
                // Port: parsed holds the root and the factory set the creation data points at.
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
                AiCreationData& creationData = parsed.CreationData;

                GroupConsideration loaded;

                CHECK(loaded.Init(creationData) == true);
                CHECK(loaded.GetBooleanOperator() == booleanOperator);
                CHECK(_logSink->GetEntries().empty());
            };

            test("and", BooleanOperator::And);
            test("OR", BooleanOperator::Or);
            test("Not", BooleanOperator::Not);
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "LoadsEachRankOperatorInAnyCasing")
        {
            // Port: the C# method's body, run once for each of its [TestCase] rows below. Each row starts with
            // BuildGroup, as NUnit runs SetUp before each row.
            auto test = [this](std::string_view text, RankOperator rankOperator)
            {
                BuildGroup();
                CAPTURE(text);

                std::string snippet = "<Consideration Type=\"Group\" RankOperator=\"" + std::string(text) + "\">\n"
                                      "    <Consideration Type=\"Group\"/>\n"
                                      "</Consideration>";
                // Port: parsed holds the root and the factory set the creation data points at.
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
                AiCreationData& creationData = parsed.CreationData;

                GroupConsideration loaded;

                CHECK(loaded.Init(creationData) == true);
                CHECK(loaded.GetRankOperator() == rankOperator);
                CHECK(_logSink->GetEntries().empty());
            };

            test("max", RankOperator::Max);
            test("MIN", RankOperator::Min);
            test("Sum", RankOperator::Sum);
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "RefusesABooleanOperatorThatNamesNoOperator")
        {
            // Port: the C# method's body, run once for each of its [TestCase] rows below. Each row starts with
            // BuildGroup, as NUnit runs SetUp before each row.
            auto test = [this](std::string_view text)
            {
                BuildGroup();
                CAPTURE(text);

                // Enum.TryParse would read "1" as Or, and "And, Or" as the two values combined, which is Or, so the last two
                // cases hold the reader to one whole name.
                std::string snippet = "<Consideration Type=\"Group\" BooleanOperator=\"" + std::string(text) + "\"/>";
                // Port: parsed holds the root and the factory set the creation data points at.
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
                AiCreationData& creationData = parsed.CreationData;

                GroupConsideration loaded;

                CHECK(loaded.Init(creationData) == false);
                CHECK(_logSink->GetEntries() ==
                      StringList{
                          "Error guard.xml Line 1, the Consideration element's BooleanOperator is not And, Or or Not, it reads \"" +
                              std::string(text) + "\"",
                      });
            };

            test("Xor");
            test("1");
            test("And, Or");
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "RefusesARankOperatorThatNamesNoOperator")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"Group\" RankOperator=\"Average\"/>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            GroupConsideration loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Consideration element's RankOperator is not Max, Min or Sum, it reads \"Average\"",
                  });
        }

        TEST_CASE_FIXTURE(GroupConsiderationSpec, "LoadsAnOrGroupThroughTheFactory")
        {
            // The factory checks the element against the group's description before it loads, so the attribute has to be
            // described. The first Tuning vetoes, so under Or the group reports the second Tuning's addend alone.
            constexpr std::string_view snippet = "<Consideration Type=\"Group\" BooleanOperator=\"Or\">\n"
                                                 "    <Consideration Type=\"Tuning\" Addend=\"3\" Multiplier=\"0\"/>\n"
                                                 "    <Consideration Type=\"Tuning\" Addend=\"2\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            std::unique_ptr<ConsiderationBase> group;
            bool created = creationData.GetFactories().GetConsiderations().TryCreate(creationData, group);

            // Port: a REQUIRE, since the C# assert outside Assert.Multiple ends the test before the group is used.
            REQUIRE_MESSAGE(created == true, "the factory accepts the BooleanOperator attribute");

            group->Calculate();

            CHECK(group->GetWeights() == WeightValues(2.0f, 1.0f, WeightValues::NoRank));
        }
    }
}
