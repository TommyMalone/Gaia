#include <doctest.h>

#include <Factories/AiCreationData.h>
#include <Helpers/AssertRecorder.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Services/Random/FixedRandomSource.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <WeightFunctions/FloatSequenceEntry.h>
#include <WeightFunctions/FloatSequenceWeightFunction.h>

#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace Gaia::Core::Tests::WeightFunctions
{
    using namespace Gaia::Core::WeightFunctions;
    using Gaia::Core::Services::Random::FixedRandomSource;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Factories::AiCreationData;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;

    /// <summary>Covers <see cref="FloatSequenceWeightFunction" />.</summary>
    class FloatSequenceWeightFunctionSpec
    {
    public:
        FloatSequenceWeightFunctionSpec()
        {
            BuildWeightFunction();
        }

        void BuildWeightFunction()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _inRangeWeights = WeightValues(2.0f, 1.0f, WeightValues::NoRank);

            _weightFunction = std::make_unique<FloatSequenceWeightFunction>(WeightValues::Vetoed);

            auto tooCloseEntry = std::make_unique<FloatSequenceEntry>(50.0f, WeightValues::Vetoed);
            auto inRangeEntry = std::make_unique<FloatSequenceEntry>(300.0f, _inRangeWeights);

            _weightFunction->AddEntry(std::move(tooCloseEntry));
            _weightFunction->AddEntry(std::move(inRangeEntry));

            // Rolls its threshold between 50 and 150 as it joins a function, and again on selection. It is left off the
            // function above, for the tests about rolling to use.
            _ownedRandomizedEntry = std::make_unique<FloatSequenceEntry>(50.0f, 150.0f, _inRangeWeights);
            _randomizedEntry = _ownedRandomizedEntry.get();
        }

    protected:
        std::unique_ptr<RecordingLogSink> _logSink;

        WeightValues _inRangeWeights;

        std::unique_ptr<FloatSequenceWeightFunction> _weightFunction;

        // Port: a function owns the entries added to it, so the fixture holds the randomized entry until a test moves it
        // into a function, and keeps a pointer to it for reading afterwards.
        std::unique_ptr<FloatSequenceEntry> _ownedRandomizedEntry;
        FloatSequenceEntry* _randomizedEntry = nullptr;
    };

    TEST_SUITE("FloatSequenceWeightFunctionSpec")
    {
        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "ReportsTheFirstEntryTheInputFallsWithin")
        {
            CHECK(_weightFunction->CalculateFloat(25.0f) == WeightValues::Vetoed);
            CHECK(_weightFunction->CalculateFloat(200.0f) == _inRangeWeights);
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec,
                          "ReportsMinimumThresholdAsExclusiveAndMaximumThresholdAsInclusive")
        {
            CHECK(_weightFunction->CalculateFloat(50.0f) == WeightValues::Vetoed);
            CHECK(_weightFunction->CalculateFloat(50.01f) == _inRangeWeights);
            CHECK(_weightFunction->CalculateFloat(300.0f) == _inRangeWeights);
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "ReportsTheDefaultAboveEveryThreshold")
        {
            CHECK(_weightFunction->CalculateFloat(500.0f) == WeightValues::Vetoed);
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "ReportsTheDefaultWhenThereAreNoEntries")
        {
            FloatSequenceWeightFunction emptyWeightFunction(WeightValues::Vetoed);

            CHECK(emptyWeightFunction.CalculateFloat(100.0f) == WeightValues::Vetoed);
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "LeavesFixedThresholdsAloneWhenTheOptionIsSelected")
        {
            // The fixture's entries were given a single threshold each, which is the common case, so selection changes
            // nothing about what they match.
            FixedRandomSource highRoll(0.9f);
            _weightFunction->SetRandomSource(highRoll);

            _weightFunction->Select();

            CHECK(_weightFunction->CalculateFloat(50.0f) == WeightValues::Vetoed);
            CHECK(_weightFunction->CalculateFloat(200.0f) == _inRangeWeights);
            CHECK(_weightFunction->CalculateFloat(500.0f) == WeightValues::Vetoed);
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "RollsNothingForAnEntryWithAFixedThreshold")
        {
            // A seeded brain replays its run only while every selection takes the same rolls. A source that took nothing
            // rolls next what an untouched source of the same seed rolls first.
            const int seed = 42;

            Xoshiro128RandomSource randomSource(seed);
            Xoshiro128RandomSource untouchedSource(seed);
            _weightFunction->SetRandomSource(randomSource);

            _weightFunction->Select();

            CHECK(randomSource.NextFloat() == untouchedSource.NextFloat());
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "RollsARandomizedEntryAsItIsAdded")
        {
            FloatSequenceWeightFunction weightFunction(WeightValues::Vetoed);
            FixedRandomSource highRoll(0.9f);
            weightFunction.SetRandomSource(highRoll);

            // Threshold is ThresholdMin, 50, until the entry joins a function. An input of 100 is above 50 and at or below
            // the 140 the roll gives, so the in-range weights it gets below show the roll has moved the threshold.
            CHECK(_randomizedEntry->GetThreshold() == 50.0f);

            weightFunction.AddEntry(std::move(_ownedRandomizedEntry));

            // A roll of 0.9 puts the threshold at 140, without waiting for a selection.
            CHECK(_randomizedEntry->GetThreshold() == 140.0f);
            CHECK(weightFunction.CalculateFloat(100.0f) == _inRangeWeights);
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "RollsARandomizedEntryAgainWhenTheOptionIsSelected")
        {
            FloatSequenceWeightFunction weightFunction(WeightValues::Vetoed);
            FixedRandomSource highRoll(0.9f);
            weightFunction.SetRandomSource(highRoll);

            weightFunction.AddEntry(std::move(_ownedRandomizedEntry));

            // The second source answers the selection's roll, so a threshold that moves shows the reroll happened.
            FixedRandomSource lowRoll(0.1f);
            weightFunction.SetRandomSource(lowRoll);
            weightFunction.Select();

            CHECK(_randomizedEntry->GetThreshold() == 60.0f);
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "HoldsTheFirstRollOfAnEntryThatDoesNotRerollOnSelect")
        {
            FloatSequenceWeightFunction weightFunction(WeightValues::Vetoed);
            FixedRandomSource highRoll(0.9f);
            weightFunction.SetRandomSource(highRoll);

            _randomizedEntry->SetRerollOnSelect(false);
            weightFunction.AddEntry(std::move(_ownedRandomizedEntry));

            FixedRandomSource lowRoll(0.1f);
            weightFunction.SetRandomSource(lowRoll);
            weightFunction.Select();

            // The entry rolled once as it was added and keeps that value for the life of the function.
            CHECK(_randomizedEntry->GetThreshold() == 140.0f);
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "ThrowsForAnEntryAddedOutOfOrder")
        {
            // The entries are tested first to last, so an entry whose threshold is below the one before it would never
            // answer, since the entries before it already take every input at or below its threshold.
            auto earlierEntry = std::make_unique<FloatSequenceEntry>(100.0f, _inRangeWeights);

            CHECK_ASSERTS(_weightFunction->AddEntry(std::move(earlierEntry)));
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "AcceptsAnEntryAtTheSameThresholdAsTheLast")
        {
            // Equal thresholds are harmless. The earlier entry answers, and the later one is never reached.
            auto repeatedEntry = std::make_unique<FloatSequenceEntry>(300.0f, WeightValues::Vetoed);

            CHECK_NO_ASSERTS(_weightFunction->AddEntry(std::move(repeatedEntry)));
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "ThrowsForARolledRangeThatOverlapsTheEntryBefore")
        {
            // An entry rolling between 250 and 350 would sometimes land below the 300 entry and sometimes above it.
            auto overlappingEntry = std::make_unique<FloatSequenceEntry>(250.0f, 350.0f, WeightValues::Vetoed);

            CHECK_ASSERTS(_weightFunction->AddEntry(std::move(overlappingEntry)));
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "ThrowsForAnEntryThatCouldRollBelowTheRangeBefore")
        {
            FloatSequenceWeightFunction weightFunction(WeightValues::Vetoed);

            auto tooEarlyEntry = std::make_unique<FloatSequenceEntry>(120.0f, 200.0f, WeightValues::Vetoed);
            auto lateEnoughEntry = std::make_unique<FloatSequenceEntry>(150.0f, 200.0f, WeightValues::Vetoed);

            weightFunction.AddEntry(std::move(_ownedRandomizedEntry));

            CHECK_ASSERTS(weightFunction.AddEntry(std::move(tooEarlyEntry)));
            CHECK_NO_ASSERTS(weightFunction.AddEntry(std::move(lateEnoughEntry)));
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "ThrowsForARangeWhoseMaximumIsBelowItsMinimum")
        {
            CHECK_ASSERTS(FloatSequenceEntry(150.0f, 50.0f, _inRangeWeights));
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "ReportsWhichEntriesRollTheirThreshold")
        {
            FloatSequenceEntry fixedEntry(100.0f, _inRangeWeights);

            CHECK(fixedEntry.IsRandomized() == false);
            CHECK(_randomizedEntry->IsRandomized() == true);
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "LoadsItsEntriesAndDefaultInOrder")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"FloatSequence\">\n"
                                                 "    <Entry Threshold=\"50\" Multiplier=\"0\"/>\n"
                                                 "    <Entry Threshold=\"300\" Addend=\"1\"/>\n"
                                                 "    <Default Multiplier=\"0\"/>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            FloatSequenceWeightFunction loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK_MESSAGE(loaded.CalculateFloat(40.0f) == WeightValues::Vetoed, "below the first threshold");
            CHECK_MESSAGE(loaded.CalculateFloat(100.0f) == WeightValues(1.0f, 1.0f, WeightValues::NoRank),
                          "between the thresholds");
            CHECK_MESSAGE(loaded.CalculateFloat(400.0f) == WeightValues::Vetoed, "above both, the default");
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "RollsALoadedEntryAsItLoads")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"FloatSequence\">\n"
                                                 "    <Entry ThresholdMin=\"10\" ThresholdMax=\"20\" Multiplier=\"0\"/>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;
            FixedRandomSource halfRoll(0.5f);
            creationData.SetRandomSource(halfRoll);

            FloatSequenceWeightFunction loaded;

            // A roll of 0.5 lands the threshold at 15, between the loaded 10 and 20, before any selection.
            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.CalculateFloat(14.0f) == WeightValues::Vetoed);
            CHECK(loaded.CalculateFloat(16.0f) == WeightValues::Neutral);
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "RefusesRerollOnSelectOnAFixedThreshold")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"FloatSequence\">\n"
                                                 "    <Entry Threshold=\"50\" RerollOnSelect=\"false\" Multiplier=\"0\"/>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            FloatSequenceWeightFunction loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK_MESSAGE((_logSink->GetEntries() ==
                           StringList{
                               "Error guard.xml Line 2, the Entry element sets RerollOnSelect on a fixed threshold",
                           }),
                          "a fixed entry has nothing to reroll");
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "RefusesARerollOnSelectThatIsNotABoolean")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"FloatSequence\">\n"
                                                 "    <Entry ThresholdMin=\"10\" ThresholdMax=\"20\" RerollOnSelect=\"sometimes\" Multiplier=\"0\"/>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            FloatSequenceWeightFunction loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 2, the Entry element's RerollOnSelect is not true or false, it reads \"sometimes\"",
                  });
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "LoadsAnEntryThatHoldsItsFirstRoll")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"FloatSequence\">\n"
                                                 "    <Entry ThresholdMin=\"10\" ThresholdMax=\"20\" RerollOnSelect=\"false\" Multiplier=\"0\"/>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;
            FixedRandomSource halfRoll(0.5f);
            creationData.SetRandomSource(halfRoll);

            FloatSequenceWeightFunction loaded;

            CHECK(loaded.Init(creationData) == true);

            // Loading rolled the threshold to 15. A selection under a source that would roll 19 leaves it there.
            FixedRandomSource highRoll(0.9f);
            loaded.SetRandomSource(highRoll);
            loaded.Select();

            CHECK(loaded.CalculateFloat(14.0f) == WeightValues::Vetoed);
            CHECK_MESSAGE(loaded.CalculateFloat(16.0f) == WeightValues::Neutral, "the entry held 15");
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "RerollsALoadedRangeOnSelectUnlessToldNotTo")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"FloatSequence\">\n"
                                                 "    <Entry ThresholdMin=\"10\" ThresholdMax=\"20\" Multiplier=\"0\"/>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;
            FixedRandomSource halfRoll(0.5f);
            creationData.SetRandomSource(halfRoll);

            FloatSequenceWeightFunction loaded;

            CHECK(loaded.Init(creationData) == true);

            // Loading rolled the threshold to 15. The entry writes no RerollOnSelect, so a selection under a source of 0.9
            // rolls it again, to 19.
            FixedRandomSource highRoll(0.9f);
            loaded.SetRandomSource(highRoll);
            loaded.Select();

            CHECK_MESSAGE(loaded.CalculateFloat(18.5f) == WeightValues::Vetoed, "the entry rolled 19");
            CHECK(loaded.CalculateFloat(19.5f) == WeightValues::Neutral);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "RefusesAnEntryMixingItsThresholdForms")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"FloatSequence\">\n"
                                                 "    <Entry Threshold=\"50\" ThresholdMin=\"10\" ThresholdMax=\"20\"/>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            FloatSequenceWeightFunction loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 2, the Entry element mixes Threshold with ThresholdMin and ThresholdMax",
                  });
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "RefusesAnEntryWithNoThresholdOrHalfARange")
        {
            // Port: the C# array of (string entry, string missingAttribute) tuples is an array of pairs.
            const std::pair<std::string_view, std::string_view> cases[] = {
                {"<Entry Multiplier=\"0\"/>", "Threshold"},
                {"<Entry ThresholdMin=\"10\" Multiplier=\"0\"/>", "ThresholdMax"},
                {"<Entry ThresholdMax=\"20\" Multiplier=\"0\"/>", "ThresholdMin"},
            };

            for (const auto& [entry, missingAttribute] : cases)
            {
                RecordingLogSink logSink;
                std::string snippet =
                    "<WeightFunction Type=\"FloatSequence\">\n    " + std::string(entry) + "\n</WeightFunction>";
                // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points
                // at.
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, logSink);
                AiCreationData& creationData = parsed.CreationData;

                FloatSequenceWeightFunction loaded;

                CHECK_MESSAGE(loaded.Init(creationData) == false, std::string(entry));
                CHECK_MESSAGE((logSink.GetEntries() ==
                               StringList{
                                   "Error guard.xml Line 2, the Entry element has no " + std::string(missingAttribute) +
                                       " attribute",
                               }),
                              std::string(entry));
            }
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "RefusesAnEntryOutOfOrder")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"FloatSequence\">\n"
                                                 "    <Entry Threshold=\"300\" Addend=\"1\"/>\n"
                                                 "    <Entry Threshold=\"50\" Multiplier=\"0\"/>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            FloatSequenceWeightFunction loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 3, the Entry element is out of order, it starts at 50 and the entry before it reaches 300",
                  });
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "RefusesAnEntryThatStartsInsideTheRolledRangeBeforeIt")
        {
            // A source of 0 rolls the range to 10, so 15 starts above the rolled threshold and inside the range. A check
            // against the rolled threshold would pass the entry on to AddEntry, which asserts.
            constexpr std::string_view snippet = "<WeightFunction Type=\"FloatSequence\">\n"
                                                 "    <Entry ThresholdMin=\"10\" ThresholdMax=\"20\" Multiplier=\"0\"/>\n"
                                                 "    <Entry Threshold=\"15\" Addend=\"1\"/>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;
            FixedRandomSource zeroRoll(0.0f);
            creationData.SetRandomSource(zeroRoll);

            FloatSequenceWeightFunction loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 3, the Entry element is out of order, it starts at 15 and the entry before it reaches 20",
                  });
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "LoadsAnEntryStartingWhereTheRangeBeforeItEnds")
        {
            // Bands that touch are what a designer writes, each starting where the one before it ends.
            constexpr std::string_view snippet = "<WeightFunction Type=\"FloatSequence\">\n"
                                                 "    <Entry ThresholdMin=\"10\" ThresholdMax=\"20\" Multiplier=\"0\"/>\n"
                                                 "    <Entry Threshold=\"20\" Addend=\"1\"/>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            FloatSequenceWeightFunction loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(FloatSequenceWeightFunctionSpec, "RefusesARangeWhoseMaximumIsBelowItsMinimum")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"FloatSequence\">\n"
                                                 "    <Entry ThresholdMin=\"20\" ThresholdMax=\"10\" Multiplier=\"0\"/>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            FloatSequenceWeightFunction loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 2, the Entry element's ThresholdMax 10 is below its ThresholdMin 20",
                  });
        }
    }
}
