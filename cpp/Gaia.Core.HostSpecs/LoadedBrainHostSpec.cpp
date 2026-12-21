#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Blackboards/BrainBlackboard.h>
#include <Brains/Brain.h>
#include <Entities/Actor.h>
#include <Entities/EntityBase.h>
#include <Factories/AiCreationData.h>
#include <Factories/AttributeDescription.h>
#include <Factories/AttributeKind.h>
#include <Factories/ComponentDescription.h>
#include <Factories/ConceptualAbstraction.h>
#include <Factories/DescriptionBuilder.h>
#include <Factories/FactorySet.h>
#include <Factories/GaiaLoader.h>
#include <Reasoners/ReasonerBase.h>
#include <Services/Time/ManualTimeSource.h>
#include <Services/Time/Seconds.h>
#include <Spatial/Vector3.h>
#include <Specifications/SpecificationNode.h>
#include <Strings/AiString.h>

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "Helpers/IntegrationFiles.h"
#include "Helpers/SameDescription.h"
#include "Helpers/StandingStringTableSink.h"
#include "HostRecordAction.h"
#include "ListLogSink.h"

namespace Gaia::Core::HostSpecs
{
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Entities::EntityBase;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Factories::AttributeDescription;
    using Gaia::Core::Factories::AttributeKind;
    using Gaia::Core::Factories::ComponentDescription;
    using Gaia::Core::Factories::ConceptualAbstraction;
    using Gaia::Core::Factories::DescriptionBuilder;
    using Gaia::Core::Factories::FactorySet;
    using Gaia::Core::Factories::GaiaLoader;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Services::Time::Seconds;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Specifications::SpecificationNode;
    using Gaia::Core::Strings::AiString;
    using Helpers::IntegrationFiles;
    using Helpers::IsSameDescription;
    using Helpers::StandingStringTableSink;

    /// <summary>
    ///     Proves a host can load and run the sniper using only the public surface. The names script checks that these
    ///     specs call no library member a C# host could not reach, so anything they call is reachable from game code.
    /// </summary>
    /// <remarks>
    ///     The behavioral assertions live in LoadedSniperSpec, in Gaia.Core.Tests. What is asserted here is the host's
    ///     side of loading, all of it through the public surface. An action type a game registers with its own description is
    ///     built by name from the file through <see cref="GaiaLoader" /> and runs. A file that gives it a child, an attribute
    ///     or a value it does not take is refused with the line, and the description and the spelling the game registered are
    ///     read back through the set. Cycle counts are generous rather than exact, so this spec does not restate how many
    ///     cycles each step of a <see cref="SequenceReasoner" /> takes.
    /// </remarks>
    class LoadedBrainHostSpec
    {
    public:
        LoadedBrainHostSpec()
        {
            LoadSniper();
        }

        void LoadSniper()
        {
            _timeSource = std::make_unique<ManualTimeSource>();
            _selections = std::make_unique<std::vector<std::string>>();
            _logSink = std::make_unique<ListLogSink>();

            _sniper = std::make_unique<Actor>();
            _sniper->SetName("Sniper");
            _sniper->SetPosition(Vector3(0.0f, 10.0f, 0.0f));

            _factories = std::make_unique<FactorySet>();
            _factories->GetActions().Register(
                "Record", [this]() -> std::unique_ptr<ActionBase>
                { return std::make_unique<HostRecordAction>(*_selections); },
                HostRecordAction::Description());

            // Port: the named argument logSink: is written positionally, after the default before it, here and below.
            GaiaLoader loader(*_factories, *_timeSource, nullptr, _logSink.get());

            std::string configurationPath = IntegrationFiles::PathOf("sniper.xml");
            std::string configurationText = IntegrationFiles::ReadAllText(configurationPath);

            // Port: the brain the C# declares inside the call as out Brain? brain is a named local declared before it,
            // here and below, and the named argument self: is written positionally.
            std::unique_ptr<Brain> brain;
            _loaded = loader.TryLoadBrain(configurationText, "sniper.xml", brain, nullptr, _sniper.get());
            // A failed load yields no brain. An empty stand-in keeps the fixture alive so
            // LoadsTheSniperThroughThePublicSurface can report the failure instead of every test failing in SetUp.
            _brain = brain != nullptr ? std::move(brain) : std::make_unique<Brain>();
            _sniper->SetBrain(_brain.get());
        }

    protected:
        std::unique_ptr<ManualTimeSource> _timeSource;
        std::unique_ptr<std::vector<std::string>> _selections;
        std::unique_ptr<ListLogSink> _logSink;
        // Port only: the sink the string table held before the fixture, put back when the fixture goes, before _logSink
        // is freed, since the fixture's loader points the table at it.
        StandingStringTableSink _standingSink;
        std::unique_ptr<FactorySet> _factories;

        // Port only: the actor and the lists RunsTheLoadedBrain writes to the blackboard, which the game owns and keeps
        // alive longer than the brain, so the fixture holds them, declared before the brain, and the actor before the
        // list that names it.
        std::optional<Actor> _patrol;
        std::vector<EntityBase*> _targetsInKillZone;
        std::vector<EntityBase*> _threatsOnRetreatRoute;

        std::unique_ptr<Actor> _sniper;
        std::unique_ptr<Brain> _brain;
        bool _loaded = false;

        /// <summary>A game-defined action with a Speed that must be 0 or above, refused through the node's own reporter.</summary>
        class HostDashAction final : public ActionBase
        {
        private:
            // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first
            // time one is read.
            struct StaticFields;

            // Port only: the shared StaticFields.
            static const StaticFields& GetStaticFields();

            static const DescriptionBuilder& Builder();

            /// <summary>Describes the Speed attribute OnInit reads by.</summary>
            static const AttributeDescription& SpeedAttribute();

        public:
            /// <summary>Describes the action for the host spec that registers it.</summary>
            static const ComponentDescription& Description();

            /// <summary>How fast the character moves, in meters per second.</summary>
            float GetSpeed() const
            {
                return _speed;
            }

        private:
            /// <summary>How fast the character moves, in meters per second.</summary>
            void SetSpeed(float value)
            {
                _speed = value;
            }

        public:
            /// <inheritdoc />
            bool IsDone() const override
            {
                return true;
            }

        protected:
            /// <summary>Reads Speed and refuses a value below 0, which parses but has no meaning a configuration could intend.</summary>
            bool OnInit(AiCreationData& creationData) override
            {
                SpecificationNode& node = creationData.GetNode();

                // Port only: the local the C# declares inside the call as out float speed.
                float speed = 0.0f;

                if (!node.ReadFloat(SpeedAttribute().GetName(), speed))
                {
                    return false;
                }

                if (speed < 0.0f)
                {
                    // Port only: the local the C# declares inside the call as out string speedText.
                    std::string speedText;
                    node.TryGetString(SpeedAttribute().GetName(), speedText);
                    node.ReportMalformed(SpeedAttribute().GetName(), speedText, "0 or above");
                    return false;
                }

                SetSpeed(speed);
                return true;
            }

        public:
            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "HostDashAction";
            }

        private:
            // Backing field of the auto-property above.
            float _speed = 0.0f;
        };
    };

    // Port only: the members of HostDashAction's StaticFields in C# order, each defined from the ones before it.
    struct LoadedBrainHostSpec::HostDashAction::StaticFields
    {
        // Port: the builder is moved out of the chain, since it is never copied.
        DescriptionBuilder Builder = std::move(
            DescriptionBuilder(ConceptualAbstraction::Actions, "Moves the character at a set speed.").Add(NameAttribute()));

        AttributeDescription SpeedAttribute = Builder.Required(
            "Speed", AttributeKind::Float, "How fast the character moves, in meters per second, 0 or above.");

        ComponentDescription Description = Builder.Build();
    };

    const LoadedBrainHostSpec::HostDashAction::StaticFields& LoadedBrainHostSpec::HostDashAction::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& LoadedBrainHostSpec::HostDashAction::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& LoadedBrainHostSpec::HostDashAction::SpeedAttribute()
    {
        return GetStaticFields().SpeedAttribute;
    }

    const ComponentDescription& LoadedBrainHostSpec::HostDashAction::Description()
    {
        return GetStaticFields().Description;
    }

    TEST_SUITE("LoadedBrainHostSpec")
    {
        TEST_CASE_FIXTURE(LoadedBrainHostSpec, "ReadsAGameComponentsDescriptionBackThroughTheSet")
        {
            // Port only: the local the C# declares inside the call as out ComponentDescription? description.
            const ComponentDescription* description = nullptr;
            bool isRegistered = _factories->GetActions().TryGetDescription("Record", description);
            REQUIRE(description != nullptr);
            REQUIRE(description->GetAttributes().size() > 1);
            const AttributeDescription& done = description->GetAttributes()[1];

            CHECK(isRegistered == true);
            // Port: the factory keeps a copy of the description it was registered with, so Is.SameAs is every field
            // equal.
            CHECK(IsSameDescription(*description, HostRecordAction::Description()));
            CHECK(description->GetAbstraction() == ConceptualAbstraction::Actions);
            CHECK(done.GetSpelling() == "Done");
            CHECK(done.GetKind() == AttributeKind::Bool);
            CHECK(done.GetDefaultText() == "true");
            CHECK_MESSAGE((!_factories->GetActions().GetTypes().empty() &&
                           _factories->GetActions().GetTypes().back() == AiString("Record")),
                          "a game's type is listed after the built-ins");
        }

        TEST_CASE_FIXTURE(LoadedBrainHostSpec, "ReadsAGameTypesSpellingBackThroughTheSet")
        {
            CHECK_MESSAGE((!_factories->GetActions().GetTypeSpellings().empty() &&
                           _factories->GetActions().GetTypeSpellings().back() == "Record"),
                          "a game's type is listed after the built-ins, spelled as the game registered it");
        }

        TEST_CASE_FIXTURE(LoadedBrainHostSpec, "RefusesARecordActionWithAStrayChild")
        {
            // The action reads no children, and its description has no slots, so a consideration nested under it by
            // mistake is refused before the action's own Init runs rather than vanishing.
            const std::string_view configurationText =
                "<Brain>\n"
                "    <Reasoner Type=\"RuleBased\">\n"
                "        <Option Type=\"ConsiderationAndAction\" Name=\"Retreat\">\n"
                "            <Action Type=\"Record\" Name=\"Retreat\" Done=\"false\">\n"
                "                <Consideration Type=\"Tuning\" Rank=\"5\"/>\n"
                "            </Action>\n"
                "        </Option>\n"
                "    </Reasoner>\n"
                "</Brain>";
            ListLogSink logSink;
            // Port only: the sink the string table held before the loader points it at logSink, put back when the test
            // ends, before logSink is freed.
            StandingStringTableSink standingSink;
            GaiaLoader loader(*_factories, *_timeSource, nullptr, &logSink);

            std::unique_ptr<Brain> brain;
            bool isLoaded = loader.TryLoadBrain(configurationText, "strays.xml", brain);

            // Port: Has.Member is a search of the errors, here and below.
            std::vector<std::string> errors = logSink.GetErrors();

            CHECK(isLoaded == false);
            CHECK(brain == nullptr);
            CHECK_MESSAGE(std::find(errors.begin(), errors.end(),
                                    "Error strays.xml Line 5, the Action element does not take Consideration elements") !=
                              errors.end(),
                          "the refusal is at the child's line");
        }

        TEST_CASE_FIXTURE(LoadedBrainHostSpec, "RefusesAnAttributeAGameComponentDoesNotDescribe")
        {
            const std::string_view configurationText =
                "<Brain>\n"
                "    <Reasoner Type=\"RuleBased\">\n"
                "        <Option Type=\"ConsiderationAndAction\" Name=\"Retreat\">\n"
                "            <Action Type=\"Record\" Name=\"Retreat\" Dnoe=\"false\"/>\n"
                "        </Option>\n"
                "    </Reasoner>\n"
                "</Brain>";
            ListLogSink logSink;
            // Port only: the sink the string table held before the loader points it at logSink, put back when the test
            // ends, before logSink is freed.
            StandingStringTableSink standingSink;
            GaiaLoader loader(*_factories, *_timeSource, nullptr, &logSink);

            std::unique_ptr<Brain> brain;
            bool isLoaded = loader.TryLoadBrain(configurationText, "strays.xml", brain);

            std::vector<std::string> errors = logSink.GetErrors();

            CHECK(isLoaded == false);
            CHECK(brain == nullptr);
            CHECK(std::find(errors.begin(), errors.end(),
                            "Error strays.xml Line 4, the Action element does not take the Dnoe attribute") != errors.end());
        }

        TEST_CASE_FIXTURE(LoadedBrainHostSpec, "ReportsAGameActionsRefusalInTheLoadersGrammar")
        {
            // A negative speed parses as a number, so the typed read accepts it. The action then refuses it through the
            // node's public reporter, so the sentence is the loader's own rather than one the action composed.
            _factories->GetActions().Register(
                "Dash", []() -> std::unique_ptr<ActionBase> { return std::make_unique<HostDashAction>(); },
                HostDashAction::Description());

            const std::string_view configurationText =
                "<Brain>\n"
                "    <Reasoner Type=\"RuleBased\">\n"
                "        <Option Type=\"ConsiderationAndAction\" Name=\"Close\">\n"
                "            <Action Type=\"Dash\" Name=\"Close\" Speed=\"-3\"/>\n"
                "        </Option>\n"
                "    </Reasoner>\n"
                "</Brain>";
            ListLogSink logSink;
            // Port only: the sink the string table held before the loader points it at logSink, put back when the test
            // ends, before logSink is freed.
            StandingStringTableSink standingSink;
            GaiaLoader loader(*_factories, *_timeSource, nullptr, &logSink);

            std::unique_ptr<Brain> brain;
            bool isLoaded = loader.TryLoadBrain(configurationText, "dash.xml", brain);

            CHECK(isLoaded == false);
            CHECK(brain == nullptr);
            CHECK((!logSink.GetErrors().empty() &&
                   logSink.GetErrors()[0] ==
                       "Error dash.xml Line 4, the Action element's Speed is not 0 or above, it reads \"-3\""));
        }

        TEST_CASE_FIXTURE(LoadedBrainHostSpec, "LoadsTheSniperThroughThePublicSurface")
        {
            CHECK(_loaded == true);
            CHECK(_brain->GetRootReasoner() != nullptr);
            CHECK_MESSAGE(_logSink->GetErrors().empty(), "a clean load reports nothing");
        }

        TEST_CASE_FIXTURE(LoadedBrainHostSpec, "RunsTheLoadedBrain")
        {
            // Port: the game owns the lists it writes, here held in the fixture and named by locals, holding the entities
            // by address, so they outlive the brain.
            std::vector<EntityBase*>& targetsInKillZone = _targetsInKillZone;
            std::vector<EntityBase*>& threatsOnRetreatRoute = _threatsOnRetreatRoute;

            // The host writes what it knows before the first cycle, not under fire and nothing in either list, and keeps
            // the two list objects, so a contact added to one below is a write the brain sees on its next cycle. With
            // nothing written the file would hide as well, since every gate carries a Missing element, but this test runs
            // the brain as a game does, with its variables written.
            _brain->GetBlackboard().SetBool("IsUnderFire", false);
            _brain->GetBlackboard().SetEntityList("TargetsInKillZone", targetsInKillZone);
            _brain->GetBlackboard().SetEntityList("ThreatsOnRetreatRoute", threatsOnRetreatRoute);

            _brain->Enable();

            Seconds oneCycleTime(1.0f);

            _timeSource->Advance(oneCycleTime);
            _sniper->Update();

            // Port: an assert outside Assert.Multiple, which ends the C# test when it fails, is a REQUIRE.
            REQUIRE_MESSAGE((*_selections == std::vector<std::string>{"Hide"}), "nothing to shoot at, so the sniper hides");

            // An actor stands in for a target in the kill zone list. The file's Snipe option asks only whether that list
            // holds a valid entity, so the actor's position is not read. The library presently fills no such list, so the
            // host fills this one.
            // Port: the fixture holds the actor, so it outlives the brain and the list that names it.
            Actor& patrol = _patrol.emplace();
            patrol.SetName("Patrol");
            patrol.SetPosition(Vector3(10.0f, 0.0f, 140.0f));
            targetsInKillZone.push_back(&patrol);

            // The shot sequence is three instantaneous steps and a two-second aim pause, and eight one-second cycles cover
            // it.
            for (int cycle = 0; cycle < 8; cycle++)
            {
                _timeSource->Advance(oneCycleTime);
                _sniper->Update();
            }

            CHECK_MESSAGE(std::find(_selections->begin(), _selections->end(), "Fire") != _selections->end(),
                          "the loaded sequence fires once the aim pause elapses");
        }
    }
}
