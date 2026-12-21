#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Considerations/ConsiderationBase.h>
#include <Considerations/ExecutionHistoryConsideration.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordAction.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubOption.h>
#include <Services/Random/FixedRandomSource.h>
#include <Services/Time/ManualTimeSource.h>
#include <Services/Time/Seconds.h>
#include <WeightFunctions/FloatSequenceEntry.h>
#include <WeightFunctions/FloatSequenceWeightFunction.h>
#include <WeightFunctions/WeightValues.h>

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace Gaia::Core::Tests::Integration
{
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Considerations::ExecutionHistoryConsideration;
    using Gaia::Core::Services::Random::FixedRandomSource;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Services::Time::Seconds;
    using Gaia::Core::WeightFunctions::FloatSequenceEntry;
    using Gaia::Core::WeightFunctions::FloatSequenceWeightFunction;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::MakeOwnedList;
    using Helpers::RecordAction;
    using Helpers::StubOption;
    using StringList = std::vector<std::string>;

    /// <summary>
    ///     Covers an option that cannot run again until a cooldown has passed, where the length of that cooldown is
    ///     rolled fresh each time the option runs.
    /// </summary>
    /// <remarks>
    ///     This spec puts the clock, the random source, a weight function and the selection lifecycle together. The
    ///     cooldown is a <see cref="FloatSequenceWeightFunction" /> on
    ///     <see cref="ExecutionHistoryConsideration.GetSinceLastRunWeightFunction" /> with a single
    ///     <see cref="FloatSequenceEntry" /> that covers the rolled cooldown and vetoes. While the time since the option last
    ///     ran is at or below that entry's <see cref="FloatSequenceEntry.GetThreshold" /> the option is vetoed, and once it
    ///     climbs above, the neutral <see cref="FloatSequenceWeightFunction.GetDefaultWeights" /> let the option run again.
    /// </remarks>
    /// <seealso>
    ///     Kevin Dill, Eugene Ray Pursel, Pat Garrity and Gino Fragomeni, "Design Patterns for the Configuration of
    ///     Utility-Based AI", I/ITSEC, 2012
    /// </seealso>
    class RandomizedCooldownSpec
    {
    public:
        RandomizedCooldownSpec()
        {
            BuildOption();
        }

        void BuildOption()
        {
            _timeSource = std::make_unique<ManualTimeSource>();

            _ownedCooldownWeightFunction = std::make_unique<FloatSequenceWeightFunction>(WeightValues::Neutral);
            _cooldownWeightFunction = _ownedCooldownWeightFunction.get();
            _quarterRoll = std::make_unique<FixedRandomSource>(0.25f);
            _cooldownWeightFunction->SetRandomSource(*_quarterRoll);

            auto coolDown = std::make_unique<FloatSequenceEntry>(10.0f, 20.0f, WeightValues::Vetoed);
            _cooldownWeightFunction->AddEntry(std::move(coolDown));

            auto consideration = std::make_unique<ExecutionHistoryConsideration>();
            consideration->SetTimeSource(*_timeSource);
            consideration->SetSinceLastRunWeightFunction(std::move(_ownedCooldownWeightFunction));

            _executed = std::make_unique<StringList>();
            StringList& executed = *_executed;
            auto recordAction = std::make_unique<RecordAction>("Option", executed);

            _option = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(consideration)),
                                                   MakeOwnedList<ActionBase>(std::move(recordAction)));
        }

    protected:
        std::unique_ptr<ManualTimeSource> _timeSource;

        // Port: the option's consideration owns the weight function once BuildOption hands it over, and the fixture keeps
        // a pointer to it to change its roll. The owning pointer holds it until then.
        std::unique_ptr<FloatSequenceWeightFunction> _ownedCooldownWeightFunction;
        FloatSequenceWeightFunction* _cooldownWeightFunction = nullptr;

        // Port: the rolls the weight function refers to and the list the action records into, which the fixture owns.
        // They are declared before the option, so they outlive it.
        std::unique_ptr<FixedRandomSource> _quarterRoll;
        std::unique_ptr<FixedRandomSource> _threeQuartersRoll;
        std::unique_ptr<StringList> _executed;

        std::unique_ptr<StubOption> _option;

        /// <summary>
        ///     Selects and deselects the option. Selection rolls a fresh cooldown length, and deselection starts the cooldown
        ///     counting.
        /// </summary>
        void RunTheOption()
        {
            _option->Select();
            _option->Deselect();
        }
    };

    TEST_SUITE("RandomizedCooldownSpec")
    {
        TEST_CASE_FIXTURE(RandomizedCooldownSpec, "IsReadyBeforeItHasEverRun")
        {
            _option->Calculate();

            CHECK(_option->IsValid() == true);
        }

        TEST_CASE_FIXTURE(RandomizedCooldownSpec, "WaitsADifferentLengthOfTimeAfterEachRun")
        {
            // A roll of 0.25 puts the first cooldown at 12.5 seconds.
            RunTheOption();

            Seconds withinTheFirstCooldownTime(10.0f);
            _timeSource->Advance(withinTheFirstCooldownTime);
            _option->Calculate();

            CHECK(_option->IsValid() == false);

            Seconds pastTheFirstCooldownTime(5.0f);
            _timeSource->Advance(pastTheFirstCooldownTime);
            _option->Calculate();

            CHECK(_option->IsValid() == true);

            // Replacing RandomSource is how a spec says the next roll came out differently. A roll of 0.75 puts the
            // second cooldown at 17.5 seconds.
            _threeQuartersRoll = std::make_unique<FixedRandomSource>(0.75f);
            _cooldownWeightFunction->SetRandomSource(*_threeQuartersRoll);

            RunTheOption();

            // Fifteen seconds was long enough after the first run and is not long enough after the second.
            Seconds withinTheSecondCooldownTime(15.0f);
            _timeSource->Advance(withinTheSecondCooldownTime);
            _option->Calculate();

            CHECK(_option->IsValid() == false);

            Seconds pastTheSecondCooldownTime(5.0f);
            _timeSource->Advance(pastTheSecondCooldownTime);
            _option->Calculate();

            CHECK(_option->IsValid() == true);
        }
    }
}
