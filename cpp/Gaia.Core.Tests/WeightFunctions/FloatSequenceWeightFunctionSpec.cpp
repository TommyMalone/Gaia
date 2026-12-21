#include <doctest.h>

#include <Helpers/AssertRecorder.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Services/Random/FixedRandomSource.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <WeightFunctions/FloatSequenceEntry.h>
#include <WeightFunctions/FloatSequenceWeightFunction.h>

#include <memory>

namespace Gaia::Core::Tests::WeightFunctions
{
    using namespace Gaia::Core::WeightFunctions;
    using Gaia::Core::Services::Random::FixedRandomSource;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Helpers::RecordingLogSink;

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

        // Skipped: LoadsItsEntriesAndDefaultInOrder, which covers only Init, loading from a file.

        // Skipped: RollsALoadedEntryAsItLoads, which covers only Init, loading from a file.

        // Skipped: RefusesRerollOnSelectOnAFixedThreshold, which covers only Init, loading from a file.

        // Skipped: RefusesARerollOnSelectThatIsNotABoolean, which covers only Init, loading from a file.

        // Skipped: LoadsAnEntryThatHoldsItsFirstRoll, which covers only Init, loading from a file.

        // Skipped: RerollsALoadedRangeOnSelectUnlessToldNotTo, which covers only Init, loading from a file.

        // Skipped: RefusesAnEntryMixingItsThresholdForms, which covers only Init, loading from a file.

        // Skipped: RefusesAnEntryWithNoThresholdOrHalfARange, which covers only Init, loading from a file.

        // Skipped: RefusesAnEntryOutOfOrder, which covers only Init, loading from a file.

        // Skipped: RefusesAnEntryThatStartsInsideTheRolledRangeBeforeIt, which covers only Init, loading from a file.

        // Skipped: LoadsAnEntryStartingWhereTheRangeBeforeItEnds, which covers only Init, loading from a file.

        // Skipped: RefusesARangeWhoseMaximumIsBelowItsMinimum, which covers only Init, loading from a file.
    }
}
