#include <doctest.h>

#include <Actions/PauseAction.h>
#include <Factories/AiCreationData.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Services/Time/ManualTimeSource.h>
#include <Services/Time/Seconds.h>
#include <Strings/AiString.h>

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Actions
{
    using namespace Gaia::Core::Actions;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Services::Time::Seconds;
    using Gaia::Core::Strings::AiString;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using StringList = std::vector<std::string>;

    /// <summary>Covers <see cref="PauseAction" />.</summary>
    /// <remarks>
    ///     The clock is a <see cref="ManualTimeSource" />, so every duration in these tests is exact. A pause is the
    ///     simplest action that takes more than one cycle to finish.
    /// </remarks>
    class PauseActionSpec
    {
    public:
        PauseActionSpec()
        {
            BuildAction();
        }

        void BuildAction()
        {
            _timeSource = std::make_unique<ManualTimeSource>();
            _logSink = std::make_unique<RecordingLogSink>();
            _duration = Seconds(10.0f);

            _pauseAction = std::make_unique<PauseAction>(_duration);
            _pauseAction->SetTimeSource(*_timeSource);
        }

    protected:
        static inline const Seconds PartOfTheDuration = Seconds(5.0f);
        static inline const Seconds PastTheDuration = Seconds(15.0f);

        std::unique_ptr<ManualTimeSource> _timeSource;
        std::unique_ptr<RecordingLogSink> _logSink;

        Seconds _duration;

        std::unique_ptr<PauseAction> _pauseAction;
    };

    TEST_SUITE("PauseActionSpec")
    {
        TEST_CASE_FIXTURE(PauseActionSpec, "IsDoneBeforeItIsEverSelected")
        {
            // An action that is not running has nothing left to finish.
            CHECK(_pauseAction->IsDone() == true);
        }

        TEST_CASE_FIXTURE(PauseActionSpec, "IsNotDoneOnTheCycleItIsSelected")
        {
            _pauseAction->Select();

            CHECK(_pauseAction->IsDone() == false);
        }

        TEST_CASE_FIXTURE(PauseActionSpec, "IsNotDoneBeforeItsDurationHasPassed")
        {
            _pauseAction->Select();

            Seconds almostTheDuration(9.0f);
            _timeSource->Advance(almostTheDuration);

            CHECK(_pauseAction->IsDone() == false);
        }

        TEST_CASE_FIXTURE(PauseActionSpec, "IsDoneWhenItsDurationHasPassedExactly")
        {
            // A duration that lands on a cycle boundary is common, so the comparison has to include the boundary.
            _pauseAction->Select();

            _timeSource->Advance(_duration);

            CHECK(_pauseAction->IsDone() == true);
        }

        TEST_CASE_FIXTURE(PauseActionSpec, "StaysDoneOnceItsDurationHasPassed")
        {
            _pauseAction->Select();

            _timeSource->Advance(PastTheDuration);

            CHECK(_pauseAction->IsDone() == true);

            _timeSource->Advance(PastTheDuration);

            CHECK(_pauseAction->IsDone() == true);
        }

        TEST_CASE_FIXTURE(PauseActionSpec, "IgnoresTimeThatPassedBeforeItWasSelected")
        {
            // The wait starts when the action is selected rather than when it was built.
            Seconds idleTime(100.0f);
            _timeSource->Advance(idleTime);

            _pauseAction->Select();

            _timeSource->Advance(PartOfTheDuration);

            CHECK(_pauseAction->IsDone() == false);
        }

        TEST_CASE_FIXTURE(PauseActionSpec, "StartsTheWaitOverWhenSelectedAgain")
        {
            _pauseAction->Select();

            _timeSource->Advance(PastTheDuration);

            _pauseAction->Deselect();
            _pauseAction->Select();

            _timeSource->Advance(PartOfTheDuration);

            CHECK(_pauseAction->IsDone() == false);
        }

        TEST_CASE_FIXTURE(PauseActionSpec, "IsDoneOnceDeselectedPartWayThroughItsWait")
        {
            // A deselected pause is not running, and an action that is not running has nothing left to finish, however
            // much of its wait was left.
            _pauseAction->Select();

            _timeSource->Advance(PartOfTheDuration);

            _pauseAction->Deselect();

            CHECK(_pauseAction->IsDone() == true);
        }

        TEST_CASE_FIXTURE(PauseActionSpec, "IsDoneImmediatelyWithNoDuration")
        {
            PauseAction pauseAction(Seconds::Zero);
            pauseAction.SetTimeSource(*_timeSource);

            pauseAction.Select();

            CHECK(pauseAction.IsDone() == true);
        }

        TEST_CASE_FIXTURE(PauseActionSpec, "LoadsItsNameAndDuration")
        {
            const std::string_view snippet = "<Action Type=\"Pause\" Name=\"Wait\" Duration=\"2\"/>";
            // Port: the parsed snippet holds the root and the factories the creation data points at, here and below.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            creationData.SetTimeSource(*_timeSource);

            AiString waitName = "Wait";
            Seconds waitTime = Seconds(2.0f);
            PauseAction loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetName() == waitName);
            CHECK(loaded.GetDuration() == waitTime);

            loaded.Select();

            CHECK_MESSAGE(loaded.IsDone() == false, "the loaded wait has just started");

            _timeSource->Advance(waitTime);

            CHECK_MESSAGE(loaded.IsDone() == true, "the loaded clock came from the creation data");
        }

        TEST_CASE_FIXTURE(PauseActionSpec, "RefusesANodeWithNoDuration")
        {
            const std::string_view snippet = "<Action Type=\"Pause\" Name=\"Wait\"/>";
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            PauseAction loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() == StringList{
                                                "Error guard.xml Line 1, the Action element has no Duration attribute",
                                            });
        }
    }
}
