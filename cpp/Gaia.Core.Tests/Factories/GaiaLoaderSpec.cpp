#include <doctest.h>

#include <Blackboards/BrainBlackboard.h>
#include <Brains/Brain.h>
#include <Entities/Actor.h>
#include <Factories/FactorySet.h>
#include <Factories/GaiaLoader.h>
#include <Reasoners/DualUtilityReasoner.h>
#include <Reasoners/RuleBasedReasoner.h>
#include <Services/Diagnostics/BrainMonitor.h>
#include <Services/Diagnostics/MonitorSettings.h>
#include <Services/Log/ILogSink.h>
#include <Services/Random/FixedRandomSource.h>
#include <Services/Random/IRandomSource.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Services/Time/ManualTimeSource.h>
#include <Specifications/SpecificationNode.h>
#include <Strings/AiString.h>
#include <Strings/AiStringTable.h>

#include <algorithm>
#include <memory>
#include <string>
#include <string_view>

#include "Helpers/RecordingLogSink.h"
#include "Helpers/SpecSupport.h"

namespace Gaia::Core::Tests::Factories
{
    using Gaia::Core::Blackboards::BrainBlackboard;
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Factories::FactorySet;
    using Gaia::Core::Factories::GaiaLoader;
    using Gaia::Core::Reasoners::DualUtilityReasoner;
    using Gaia::Core::Services::Diagnostics::MonitorSettings;
    using Gaia::Core::Services::Log::ILogSink;
    using Gaia::Core::Services::Random::FixedRandomSource;
    using Gaia::Core::Services::Random::IRandomSource;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Specifications::SpecificationNode;
    using Gaia::Core::Strings::AiString;
    using Gaia::Core::Strings::AiStringTable;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;

    /// <summary>Covers <see cref="GaiaLoader" />, the brains it builds and the loads it refuses.</summary>
    /// <remarks>
    ///     A whole brain loading and running lives in <see cref="Integration.LoadedSniperSpec" /> and
    ///     <see cref="Integration.LoadedGuardSpec" />, which load the sniper and the guard through this surface. The brains
    ///     loaded here hold a single reasoner and none is run, so what these tests assert is the loader's own behavior rather
    ///     than any brain's decisions. That is what it refuses and reports, what it attaches to each brain and the stream it
    ///     gives each one.
    /// </remarks>
    class GaiaLoaderSpec
    {
    public:
        GaiaLoaderSpec()
        {
            BuildLoader();
        }

        // Port only: the destructor, which points the string table back at the sink it held before the fixture, since
        // every loader a test makes points it at a sink the test frees. In C# the collector keeps that sink alive.
        ~GaiaLoaderSpec()
        {
            AiStringTable::SetLogSink(_standingStringTableSink);
        }

        void BuildLoader()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _timeSource = std::make_unique<ManualTimeSource>();

            // A master is supplied so the loader reports no rolled seed into the sink the tests read.
            // Port: the master and the factory set the C# makes inline are kept in fixture members, since the loader
            // holds both by address.
            std::unique_ptr<FixedRandomSource> master = std::make_unique<FixedRandomSource>(0.0f);
            _factories = std::make_unique<FactorySet>();
            _loader = std::make_unique<GaiaLoader>(*_factories, *_timeSource, master.get(), _logSink.get());
            _master = std::move(master);
        }

    protected:
        static constexpr std::string_view SourceName = "guard.xml";

        std::unique_ptr<RecordingLogSink> _logSink;
        std::unique_ptr<ManualTimeSource> _timeSource;

        // Port only: what the loader the fixture builds holds by address, declared before it so they outlive it, and the
        // sink the string table held before it.
        std::unique_ptr<FixedRandomSource> _master;
        std::unique_ptr<FactorySet> _factories;
        ILogSink& _standingStringTableSink = AiStringTable::GetLogSink();

        std::unique_ptr<GaiaLoader> _loader;

        /// <summary>The seed of the stream a loaded brain was given.</summary>
        /// <remarks>A brain hands out no source of its own, so what a spec can read is the one its load handed down to the reasoner.</remarks>
        // Port: the two C# casts are static_casts, since the port has no RTTI. Each test hands this a brain its loader
        // loaded over a DualUtility reasoner with a source derived from a Xoshiro128 master.
        static int SeedOf(Brain& brain)
        {
            return static_cast<Xoshiro128RandomSource&>(
                       static_cast<DualUtilityReasoner*>(brain.GetRootReasoner())->GetRandomSource())
                .GetSeed();
        }

        // Port only: Is.SameAs on the settings a monitor was made with. The monitor keeps its own copy of the settings, so
        // the same settings are every setting equal.
        static bool IsSameSettings(const MonitorSettings& actual, const MonitorSettings& expected)
        {
            return actual.GetCycleCapacity() == expected.GetCycleCapacity() &&
                   actual.GetOptionCapacity() == expected.GetOptionCapacity() &&
                   actual.GetDoneWarningWindow() == expected.GetDoneWarningWindow() &&
                   actual.GetNothingEligibleForSelectionWarningWindow() ==
                       expected.GetNothingEligibleForSelectionWarningWindow();
        }
    };

    TEST_SUITE("GaiaLoaderSpec")
    {
        TEST_CASE_FIXTURE(GaiaLoaderSpec, "PointsTheStringTableAtItsSink")
        {
            // The table is process wide, so the standing sink is put back afterward. The colliding pair is the one
            // AiStringTableSpec derives, and it stays registered for the rest of the run.
            ILogSink& standingSink = AiStringTable::GetLogSink();

            // Port: the C# try block. Nothing in it throws, so the block below runs after it as the finally would.
            {
                RecordingLogSink hostSink;
                // Port: the factory set and the source the C# makes inline are named locals, since the loader holds them
                // by address, and the loader the C# discards is a named local the test never reads.
                FactorySet factories;
                FixedRandomSource master(0.0f);
                GaiaLoader discarded(factories, *_timeSource, &master, &hostSink);

                AiString first = "ba";
                AiString collider = "a\xC2\x82";

                CHECK_MESSAGE((first == collider) == true, "the two texts share a hash");
                CHECK_MESSAGE(std::any_of(hostSink.GetEntries().begin(), hostSink.GetEntries().end(),
                                          [](const std::string& entry)
                                          { return entry.find("hash to the same value") != std::string::npos; }),
                              "constructing the loader pointed the table's report at the host's sink");
            }
            // Port: the C# finally block.
            {
                AiStringTable::SetLogSink(standingSink);
            }
        }

        TEST_CASE_FIXTURE(GaiaLoaderSpec, "LoadsABrainFromConfigurationText")
        {
            const std::string_view snippet = "<Brain>\n"
                                             "    <Reasoner Type=\"RuleBased\"/>\n"
                                             "</Brain>";

            // Port: the brain the C# declares inside the call as out Brain? brain is a named local declared before it,
            // here and below, and a read through a brain the C# dereferences with ! checks first that it is there.
            std::unique_ptr<Brain> brain;
            bool loaded = _loader->TryLoadBrain(snippet, SourceName, brain);

            CHECK(loaded == true);
            // Port: Is.InstanceOf is the type name the reasoner gives, here and below.
            CHECK((brain != nullptr && brain->GetRootReasoner() != nullptr &&
                   brain->GetRootReasoner()->GetTypeName() == "RuleBasedReasoner"));
            CHECK_MESSAGE(_logSink->GetEntries().empty(), "a clean load reports nothing");
        }

        TEST_CASE_FIXTURE(GaiaLoaderSpec, "WatchesEveryBrainItLoadsUnderItsDiagnostics")
        {
            const std::string_view snippet = "<Brain>\n"
                                             "    <Reasoner Type=\"RuleBased\"/>\n"
                                             "</Brain>";
            MonitorSettings settings(32, 4);
            _loader->SetDiagnostics(settings);

            std::unique_ptr<Brain> first;
            _loader->TryLoadBrain(snippet, SourceName, first);
            std::unique_ptr<Brain> second;
            _loader->TryLoadBrain(snippet, SourceName, second);

            CHECK((first != nullptr && first->GetMonitor() != nullptr));
            CHECK((first != nullptr && first->GetMonitor() != nullptr &&
                   IsSameSettings(first->GetMonitor()->GetSettings(), settings)));
            CHECK_MESSAGE((first != nullptr && first->GetMonitor() != nullptr &&
                           first->GetMonitor()->GetReasonerMonitors().size() == 1),
                          "the loaded tree is walked at attach");
            CHECK_MESSAGE((first != nullptr && second != nullptr && second->GetMonitor() != first->GetMonitor()),
                          "each brain gets a monitor of its own");
        }

        TEST_CASE_FIXTURE(GaiaLoaderSpec, "LetsOneLoadCarryItsOwnDiagnostics")
        {
            const std::string_view snippet = "<Brain>\n"
                                             "    <Reasoner Type=\"RuleBased\"/>\n"
                                             "</Brain>";
            MonitorSettings closeWatch(1024, 16);

            std::unique_ptr<Brain> fleetBrain;
            _loader->TryLoadBrain(snippet, SourceName, fleetBrain);
            // Port: the named argument diagnostics: closeWatch is written positionally, after the defaults before it, here
            // and below.
            std::unique_ptr<Brain> watchedBrain;
            _loader->TryLoadBrain(snippet, SourceName, watchedBrain, nullptr, nullptr, nullptr, nullptr, closeWatch);

            CHECK_MESSAGE((fleetBrain != nullptr && fleetBrain->GetMonitor() == nullptr),
                          "a loader carrying no settings attaches nothing");
            CHECK((watchedBrain != nullptr && watchedBrain->GetMonitor() != nullptr &&
                   IsSameSettings(watchedBrain->GetMonitor()->GetSettings(), closeWatch)));
        }

        TEST_CASE_FIXTURE(GaiaLoaderSpec, "PrefersTheDiagnosticsOneLoadCarriesOverItsOwn")
        {
            // The loader is given settings of its own here, so the brain has the load's and the loader's to choose
            // between, and takes the ones the load carries.
            const std::string_view snippet = "<Brain>\n"
                                             "    <Reasoner Type=\"RuleBased\"/>\n"
                                             "</Brain>";
            MonitorSettings fleetWatch(32, 4);
            MonitorSettings closeWatch(1024, 16);
            _loader->SetDiagnostics(fleetWatch);

            std::unique_ptr<Brain> watchedBrain;
            _loader->TryLoadBrain(snippet, SourceName, watchedBrain, nullptr, nullptr, nullptr, nullptr, closeWatch);

            CHECK((watchedBrain != nullptr && watchedBrain->GetMonitor() != nullptr &&
                   IsSameSettings(watchedBrain->GetMonitor()->GetSettings(), closeWatch)));
        }

        // Skipped: SetsItsFaultPolicyOnEveryBrainItLoads, which covers only FaultPolicy, not in C++ since the port throws
        // none.

        TEST_CASE_FIXTURE(GaiaLoaderSpec, "YieldsNoBrainFromAMalformedDocument")
        {
            std::unique_ptr<Brain> brain;
            bool loaded = _loader->TryLoadBrain("<Brain>", SourceName, brain);

            CHECK(loaded == false);
            CHECK(brain == nullptr);
            CHECK(_logSink->GetEntries().size() == 1);
            CHECK((!_logSink->GetEntries().empty() &&
                   _logSink->GetEntries()[0].starts_with("Error guard.xml Line 1, the document could not be parsed.")));
        }

        TEST_CASE_FIXTURE(GaiaLoaderSpec, "YieldsNoBrainWhenAComponentRefusesItsConfiguration")
        {
            const std::string_view snippet = "<Brain>\n"
                                             "    <Reasoner Type=\"Nope\"/>\n"
                                             "</Brain>";

            std::unique_ptr<Brain> brain;
            bool loaded = _loader->TryLoadBrain(snippet, SourceName, brain);

            CHECK(loaded == false);
            CHECK(brain == nullptr);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 2, the Reasoner element's type Nope is not registered",
                  });
        }

        TEST_CASE_FIXTURE(GaiaLoaderSpec, "RefusesARootThatIsNotABrain")
        {
            const std::string_view snippet = "<Brian>\n"
                                             "    <Reasoner Type=\"RuleBased\"/>\n"
                                             "</Brian>";

            std::unique_ptr<Brain> brain;
            bool loaded = _loader->TryLoadBrain(snippet, SourceName, brain);

            CHECK(loaded == false);
            CHECK(brain == nullptr);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Brian element is not a Brain element, which a document's root is",
                  });
        }

        TEST_CASE_FIXTURE(GaiaLoaderSpec, "TakesTheRootNameInAnyCasing")
        {
            const std::string_view snippet = "<brain>\n"
                                             "    <Reasoner Type=\"RuleBased\"/>\n"
                                             "</brain>";

            std::unique_ptr<Brain> brain;
            bool loaded = _loader->TryLoadBrain(snippet, SourceName, brain);

            CHECK_MESSAGE(loaded == true, "names match in any casing");
            CHECK((brain != nullptr && brain->GetRootReasoner() != nullptr &&
                   brain->GetRootReasoner()->GetTypeName() == "RuleBasedReasoner"));
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(GaiaLoaderSpec, "LoadsManyBrainsFromOneParsedTree")
        {
            const std::string_view snippet = "<Brain>\n"
                                             "    <Reasoner Type=\"RuleBased\"/>\n"
                                             "</Brain>";

            // Port: the root the C# declares inside the call as out SpecificationNode? root is a named local declared
            // before it, here and below.
            std::shared_ptr<SpecificationNode> root;
            bool parsed = _loader->TryParse(snippet, SourceName, root);
            // Port only: C# fails the test at the first read through the null root, where the C++ would crash.
            REQUIRE(root != nullptr);

            std::unique_ptr<Brain> first;
            bool firstLoaded = _loader->TryLoadBrain(*root, first);
            std::unique_ptr<Brain> second;
            bool secondLoaded = _loader->TryLoadBrain(*root, second);

            CHECK((parsed && firstLoaded && secondLoaded) == true);
            CHECK_MESSAGE((first != nullptr && second != nullptr &&
                           first->GetRootReasoner() != second->GetRootReasoner()),
                          "each load builds its own components");
            CHECK_MESSAGE((first != nullptr && second != nullptr && &first->GetBlackboard() != &second->GetBlackboard()),
                          "each load makes its own blackboard");
        }

        TEST_CASE_FIXTURE(GaiaLoaderSpec, "GivesTheLoadedBrainABlackboardTheHostKept")
        {
            const std::string_view snippet = "<Brain>\n"
                                             "    <Reasoner Type=\"RuleBased\"/>\n"
                                             "</Brain>";
            // Port: the blackboard is made shared, since the brain shares the one it is handed.
            std::shared_ptr<BrainBlackboard> kept = std::make_shared<BrainBlackboard>();
            kept->SetBool("SawPlayer", true);

            std::unique_ptr<Brain> brain;
            bool loaded = _loader->TryLoadBrain(snippet, SourceName, brain, nullptr, nullptr, kept);

            CHECK(loaded == true);
            CHECK_MESSAGE((brain != nullptr && &brain->GetBlackboard() == kept.get()),
                          "the brain keeps the given blackboard over making its own");
            // Port only: the local the C# declares inside the call as out bool sawPlayer.
            bool sawPlayer = false;
            CHECK_MESSAGE((brain != nullptr && brain->GetBlackboard().TryGetBool("SawPlayer", sawPlayer) && sawPlayer) ==
                              true,
                          "what was written before the load is still there after it");
        }

        TEST_CASE_FIXTURE(GaiaLoaderSpec, "GivesEachBrainAStreamOfItsOwn")
        {
            const std::string_view snippet = "<Brain>\n"
                                             "    <Reasoner Type=\"DualUtility\"/>\n"
                                             "</Brain>";
            Xoshiro128RandomSource masterStream(7);
            // Port: the factory set the C# makes inline is a named local, since the loader holds it by address, here and
            // below.
            FactorySet factories;
            GaiaLoader seededLoader(factories, *_timeSource, &masterStream, _logSink.get());

            std::shared_ptr<SpecificationNode> root;
            bool parsed = seededLoader.TryParse(snippet, SourceName, root);
            // Port only: C# fails the test at the first read through the null root, where the C++ would crash.
            REQUIRE(root != nullptr);

            std::unique_ptr<Brain> first;
            bool firstLoaded = seededLoader.TryLoadBrain(*root, first);
            std::unique_ptr<Brain> second;
            bool secondLoaded = seededLoader.TryLoadBrain(*root, second);

            // Port only: C# fails the test at the first read through a null brain or root reasoner, where the C++
            // would crash.
            REQUIRE((first != nullptr && first->GetRootReasoner() != nullptr));
            REQUIRE((second != nullptr && second->GetRootReasoner() != nullptr));
            // Port: the C# casts are static_casts, since the port has no RTTI and the loads above made DualUtility
            // reasoners, here and below.
            DualUtilityReasoner& firstReasoner = *static_cast<DualUtilityReasoner*>(first->GetRootReasoner());
            DualUtilityReasoner& secondReasoner = *static_cast<DualUtilityReasoner*>(second->GetRootReasoner());

            CHECK((parsed && firstLoaded && secondLoaded) == true);
            CHECK_MESSAGE(&firstReasoner.GetRandomSource() != static_cast<IRandomSource*>(&masterStream),
                          "the master seeds streams rather than being handed out");
            CHECK_MESSAGE(&firstReasoner.GetRandomSource() != &secondReasoner.GetRandomSource(),
                          "one character's rolls never shift another's");
            // Port: each draw is taken into a local first, since C++ leaves the order of an operator's operands open and
            // C# draws from the first source, then the second.
            float firstDraw = firstReasoner.GetRandomSource().NextFloat();
            float secondDraw = secondReasoner.GetRandomSource().NextFloat();
            CHECK_MESSAGE(firstDraw != secondDraw,
                          "the two sources were seeded from different draws of the master, so their streams differ");
        }

        TEST_CASE_FIXTURE(GaiaLoaderSpec, "ScriptsABrainThroughASourceHandedToItsLoad")
        {
            const std::string_view snippet = "<Brain>\n"
                                             "    <Reasoner Type=\"DualUtility\"/>\n"
                                             "</Brain>";
            FixedRandomSource scriptedRolls(0.5f);

            std::shared_ptr<SpecificationNode> root;
            bool parsed = _loader->TryParse(snippet, SourceName, root);
            // Port only: C# fails the test at the first read through the null root, where the C++ would crash.
            REQUIRE(root != nullptr);
            std::unique_ptr<Brain> brain;
            bool loaded = _loader->TryLoadBrain(*root, brain, nullptr, nullptr, nullptr, &scriptedRolls);

            // Port only: C# fails the test at the first read through a null brain or root reasoner, where the C++
            // would crash.
            REQUIRE((brain != nullptr && brain->GetRootReasoner() != nullptr));
            DualUtilityReasoner& reasoner = *static_cast<DualUtilityReasoner*>(brain->GetRootReasoner());

            CHECK((parsed && loaded) == true);
            CHECK_MESSAGE(&reasoner.GetRandomSource() == static_cast<IRandomSource*>(&scriptedRolls),
                          "a source handed to the load is the brain's own");
        }

        TEST_CASE_FIXTURE(GaiaLoaderSpec, "GivesANamedBrainTheSameStreamInAnyLoadOrder")
        {
            // Two loaders on one master seed load the same pair of characters, Aster first for one and last for the
            // other, so where Aster sits in line is the only thing that differs between its two brains. One parsed tree
            // serves both loaders, since loading reads a tree and only the reader ever writes to one.
            const int masterSeed = 7;
            const std::string_view snippet = "<Brain>\n"
                                             "    <Reasoner Type=\"DualUtility\"/>\n"
                                             "</Brain>";
            Actor aster;
            aster.SetName("Aster");
            Actor briar;
            briar.SetName("Briar");

            // Port: the factory sets and the master sources the C# makes inline are named locals.
            FactorySet factoriesWithAsterFirst;
            Xoshiro128RandomSource masterWithAsterFirst(masterSeed);
            GaiaLoader loaderWithAsterFirst(factoriesWithAsterFirst, *_timeSource, &masterWithAsterFirst,
                                            _logSink.get());
            FactorySet factoriesWithAsterLast;
            Xoshiro128RandomSource masterWithAsterLast(masterSeed);
            GaiaLoader loaderWithAsterLast(factoriesWithAsterLast, *_timeSource, &masterWithAsterLast, _logSink.get());

            std::shared_ptr<SpecificationNode> root;
            loaderWithAsterFirst.TryParse(snippet, SourceName, root);
            // Port only: C# fails the test at the first read through the null root, where the C++ would crash.
            REQUIRE(root != nullptr);

            // Port: the named argument self: is written positionally, and each brain the C# discards with out Brain? _
            // is a named local the test never reads.
            std::unique_ptr<Brain> asterLoadedFirst;
            loaderWithAsterFirst.TryLoadBrain(*root, asterLoadedFirst, nullptr, &aster);
            std::unique_ptr<Brain> briarLoadedSecond;
            loaderWithAsterFirst.TryLoadBrain(*root, briarLoadedSecond, nullptr, &briar);

            std::unique_ptr<Brain> briarLoadedFirst;
            loaderWithAsterLast.TryLoadBrain(*root, briarLoadedFirst, nullptr, &briar);
            std::unique_ptr<Brain> asterLoadedLast;
            loaderWithAsterLast.TryLoadBrain(*root, asterLoadedLast, nullptr, &aster);

            // Port only: C# fails the test at the first read through a null brain or root reasoner, where the C++
            // would crash.
            REQUIRE((asterLoadedFirst != nullptr && asterLoadedFirst->GetRootReasoner() != nullptr));
            REQUIRE((asterLoadedLast != nullptr && asterLoadedLast->GetRootReasoner() != nullptr));
            CHECK_MESSAGE(SeedOf(*asterLoadedFirst) == SeedOf(*asterLoadedLast),
                          "a named brain's stream comes from the master seed and its name, not its place in line");
        }

        TEST_CASE_FIXTURE(GaiaLoaderSpec, "GivesUnnamedActorsBrainsStreamsOfTheirOwn")
        {
            // An actor that was never named carries the empty name, and deriving from it would hand every such brain
            // one stream, so an unnamed brain costs the master a draw instead, the way a brain with no actor does.
            const std::string_view snippet = "<Brain>\n"
                                             "    <Reasoner Type=\"DualUtility\"/>\n"
                                             "</Brain>";
            FactorySet factories;
            Xoshiro128RandomSource master(7);
            GaiaLoader loader(factories, *_timeSource, &master, _logSink.get());

            // Port: the two actors the C# makes inline are named locals, since a brain names its actor by address.
            Actor firstActor;
            Actor secondActor;

            std::shared_ptr<SpecificationNode> root;
            loader.TryParse(snippet, SourceName, root);
            // Port only: C# fails the test at the first read through the null root, where the C++ would crash.
            REQUIRE(root != nullptr);
            std::unique_ptr<Brain> firstBrain;
            loader.TryLoadBrain(*root, firstBrain, nullptr, &firstActor);
            std::unique_ptr<Brain> secondBrain;
            loader.TryLoadBrain(*root, secondBrain, nullptr, &secondActor);

            // Port only: C# fails the test at the first read through a null brain or root reasoner, where the C++
            // would crash.
            REQUIRE((firstBrain != nullptr && firstBrain->GetRootReasoner() != nullptr));
            REQUIRE((secondBrain != nullptr && secondBrain->GetRootReasoner() != nullptr));
            CHECK_MESSAGE(SeedOf(*firstBrain) != SeedOf(*secondBrain),
                          "two unnamed brains get streams of their own rather than the one the empty name would derive");
        }

        TEST_CASE_FIXTURE(GaiaLoaderSpec, "ReportsTheSeedItRolledWhenGivenNoRandomSource")
        {
            RecordingLogSink seedSink;

            // Port: the factory set the C# makes inline is a named local, and the loader it discards is a named local the
            // test never reads.
            FactorySet factories;
            GaiaLoader discarded(factories, *_timeSource, nullptr, &seedSink);

            CHECK(seedSink.GetEntries().size() == 1);
            CHECK_MESSAGE((!seedSink.GetEntries().empty() &&
                           seedSink.GetEntries()[0].starts_with("Message Gaia random seed ")),
                          "the reported seed is what reproduces the run");
        }
    }
}
