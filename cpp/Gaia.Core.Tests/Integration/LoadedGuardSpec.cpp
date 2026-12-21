#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Blackboards/BrainBlackboard.h>
#include <Brains/Brain.h>
#include <Entities/Actor.h>
#include <Entities/EntityBase.h>
#include <Factories/FactorySet.h>
#include <Factories/GaiaLoader.h>
#include <Helpers/IntegrationFiles.h>
#include <Helpers/RecordAction.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StandingStringTableSink.h>
#include <Helpers/StubEntity.h>
#include <Services/Log/ILogSink.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Services/Time/ManualTimeSource.h>
#include <Services/Time/Seconds.h>
#include <Specifications/SpecificationNode.h>
#include <Strings/AiStringTable.h>

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Integration
{
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Entities::EntityBase;
    using Gaia::Core::Factories::FactorySet;
    using Gaia::Core::Factories::GaiaLoader;
    using Gaia::Core::Services::Log::ILogSink;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Services::Time::Seconds;
    using Gaia::Core::Specifications::SpecificationNode;
    using Gaia::Core::Strings::AiStringTable;
    using Helpers::IntegrationFiles;
    using Helpers::RecordAction;
    using Helpers::RecordingLogSink;
    using Helpers::StandingStringTableSink;
    using Helpers::StringList;
    using Helpers::StubEntity;

    /// <summary>
    ///     Loads the guard from guard.xml, proving that the retention behavior <see cref="GuardSpec" /> assembles by hand
    ///     can ship as a configuration file.
    /// </summary>
    /// <remarks>
    ///     GuardSpec varies the <see cref="ExecutionHistoryConsideration.GetRankRetentionFactor" /> per test. What is
    ///     asserted here is that the file expresses the same brain at its authored factor. As a game's sensors would, the spec
    ///     writes SecondsSinceNoise before each cycle once a noise has been heard, and adds threats to the list it set on the
    ///     blackboard at setup.
    /// </remarks>
    class LoadedGuardSpec
    {
    public:
        LoadedGuardSpec()
        {
            LoadGuard();
        }

        // Port only: the destructor, which points the string table back at the sink it held before the fixture, since
        // every loader a test makes points it at a sink the fixture or the test frees. In C# the collector keeps that sink
        // alive.
        ~LoadedGuardSpec()
        {
            AiStringTable::SetLogSink(_standingStringTableSink);
        }

        void LoadGuard()
        {
            _timeSource = std::make_unique<ManualTimeSource>();
            _executed = std::make_unique<StringList>();
            _logSink = std::make_unique<RecordingLogSink>();
            _threats = std::make_unique<std::vector<EntityBase*>>();
            _noiseHeardTime = std::nullopt;

            _guard = std::make_unique<Actor>();
            _guard->SetName("Guard");

            FactorySet factories;
            factories.GetActions().Register(
                "Record", [this]() -> std::unique_ptr<ActionBase> { return std::make_unique<RecordAction>(*_executed); },
                RecordAction::Description());

            std::string configurationText = IntegrationFiles::ReadAllText(ConfigurationPath);

            // Port: the master source the C# makes inline is a named local, since the loader holds it by address.
            Xoshiro128RandomSource master(1);
            GaiaLoader loader(factories, *_timeSource, &master, _logSink.get());

            std::unique_ptr<Brain> brain = nullptr;
            // Port only: the local the C# declares inside the call as out SpecificationNode? root.
            std::shared_ptr<SpecificationNode> root;
            // Port: the named argument self: is written positionally.
            _loaded = loader.TryParse(configurationText, "guard.xml", root) &&
                      loader.TryLoadBrain(*root, brain, nullptr, _guard.get());

            // A failed load yields no brain. An empty stand-in keeps the fixture alive so LoadsTheWholeBrainFromTheFile can
            // report the failure instead of every test failing in SetUp.
            _brain = brain != nullptr ? std::move(brain) : std::make_unique<Brain>();
            _guard->SetBrain(_brain.get());

            _brain->GetBlackboard().SetEntityList("Threats", *_threats);

            _brain->Enable();
        }

    protected:
        static inline const std::string ConfigurationPath = IntegrationFiles::PathOf("guard.xml");

        static inline const Seconds OneCycleTime = Seconds(1.0f);
        static inline const Seconds StaysRecentTime = Seconds(3.0f);

        std::unique_ptr<ManualTimeSource> _timeSource;
        std::unique_ptr<StringList> _executed;
        std::unique_ptr<RecordingLogSink> _logSink;
        std::unique_ptr<std::vector<EntityBase*>> _threats;

        // Port only: the threats a test makes appear, which the game would own and keep alive longer than the brain whose
        // blackboard names them, so the fixture owns them, declared before the brain.
        std::vector<std::unique_ptr<StubEntity>> _ownedThreats;

        /// <summary>When the noise happened, or null while none has.</summary>
        std::optional<Seconds> _noiseHeardTime;

        std::unique_ptr<Actor> _guard;
        std::unique_ptr<Brain> _brain;
        bool _loaded = false;

        // Port only: the sink the string table held before the fixture, which the destructor puts back.
        ILogSink& _standingStringTableSink = AiStringTable::GetLogSink();

        /// <summary>Marks the noise as heard now, so every later cycle writes how long ago it was.</summary>
        void HearNoise()
        {
            _noiseHeardTime = _timeSource->GetCurrentTime();
        }

        /// <summary>Runs a cycle one second on from the previous one.</summary>
        void Cycle()
        {
            Cycle(OneCycleTime);
        }

        /// <summary>Advances the clock, writes how long ago the noise happened as a sensor would, and runs one cycle.</summary>
        void Cycle(Seconds delta)
        {
            _timeSource->Advance(delta);

            if (_noiseHeardTime.has_value())
            {
                Seconds timeSince = _timeSource->GetCurrentTime() - _noiseHeardTime.value();
                _brain->GetBlackboard().SetFloat("SecondsSinceNoise", static_cast<float>(timeSince.GetValue()));
            }

            _guard->Update();
        }

        // Port only: Replace, string.Replace, every occurrence of the old text replaced with the new.
        static std::string Replace(std::string_view text, std::string_view oldValue, std::string_view newValue)
        {
            std::string replaced;
            std::size_t start = 0;

            for (std::size_t found = text.find(oldValue); found != std::string_view::npos;
                 found = text.find(oldValue, start))
            {
                replaced.append(text.substr(start, found - start)).append(newValue);
                start = found + oldValue.size();
            }

            replaced.append(text.substr(start));
            return replaced;
        }
    };

    TEST_SUITE("LoadedGuardSpec")
    {
        TEST_CASE_FIXTURE(LoadedGuardSpec, "LoadsTheWholeBrainFromTheFile")
        {
            CHECK(_loaded == true);
            CHECK(_brain->GetRootReasoner() != nullptr);
            // Port: Has.None.StartsWith is std::none_of over the entries.
            CHECK_MESSAGE(std::none_of(_logSink->GetEntries().begin(), _logSink->GetEntries().end(),
                                       [](const std::string& entry) { return entry.starts_with("Error"); }),
                          "a clean load reports nothing");
        }

        TEST_CASE_FIXTURE(LoadedGuardSpec, "RefusesARankSpelledWrongOnATrueElement")
        {
            // The True element on line 11 carries the Fight option's rank. Misspelled, the rank would load as nothing
            // and the guard would patrol past a known threat, so the load refuses it at that line.
            std::string misspelled =
                Replace(IntegrationFiles::ReadAllText(ConfigurationPath), "<True Rank=\"10\"/>", "<True Ranck=\"10\"/>");

            FactorySet factories;
            factories.GetActions().Register(
                "Record", [this]() -> std::unique_ptr<ActionBase> { return std::make_unique<RecordAction>(*_executed); },
                RecordAction::Description());

            RecordingLogSink logSink;
            // Port only: puts the string table's sink back before logSink is freed, since the loader points the table at
            // it. In C# the collector keeps the sink alive.
            StandingStringTableSink standingSink;
            // Port: the master source the C# makes inline is a named local, since the loader holds it by address.
            Xoshiro128RandomSource master(1);
            GaiaLoader loader(factories, *_timeSource, &master, &logSink);

            // Port only: the local the C# declares inside the call as out Brain? brain.
            std::unique_ptr<Brain> brain;
            // Port: the named argument self: is written positionally.
            bool loaded = loader.TryLoadBrain(misspelled, "guard.xml", brain, nullptr, _guard.get());

            CHECK_MESSAGE(misspelled.find("Ranck") != std::string::npos, "the file's line 11 is the one rewritten");
            CHECK(loaded == false);
            CHECK(brain == nullptr);
            CHECK_MESSAGE((logSink.GetEntries() ==
                               StringList{
                                   "Error guard.xml Line 11, the True element does not take the Ranck attribute",
                                   "Error guard.xml Line 9, the Consideration element's type EntityExists failed to initialize",
                                   "Error guard.xml Line 6, the Option element's type ConsiderationAndAction failed to initialize",
                                   "Error guard.xml Line 2, the Reasoner element's type DualUtility failed to initialize",
                               }),
                          "the refusal, then one line per enclosing component, the weight function being the element refused");
        }

        TEST_CASE_FIXTURE(LoadedGuardSpec, "KeepsWalkingAfterTheNoiseFadesOnItsAuthoredRetention")
        {
            // The Inertia pattern, straight from the file. Six tenths of rank 5 is 3, which still beats patrolling
            // at 0 once the noise has faded, so the walk continues instead of turning back.
            HearNoise();
            Cycle();

            Cycle(StaysRecentTime + OneCycleTime);

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "Investigate.Select", "Investigate.Update",
                                    "Investigate.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(LoadedGuardSpec, "DropsTheWalkForAThreatOnItsAuthoredRetention")
        {
            // Rank 10 sits above anything retention can keep.
            HearNoise();
            Cycle();

            // Port: the fixture owns the intruder, and the list names it.
            StubEntity& intruder = *_ownedThreats.emplace_back(std::make_unique<StubEntity>("Intruder"));
            _threats->push_back(&intruder);
            Cycle();

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "Investigate.Select", "Investigate.Update",
                                    "Investigate.Deselect", "Fight.Select", "Fight.Update",
                                    // @formatter:on
                                });
        }
    }
}
