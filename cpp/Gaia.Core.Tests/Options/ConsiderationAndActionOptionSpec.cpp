#include <doctest.h>

#include <Considerations/ConsiderationBase.h>
#include <Considerations/GroupConsideration.h>
#include <Considerations/TuningConsideration.h>
#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordingGroupConsideration.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Options/ConsiderationAndActionOption.h>
#include <Options/OptionBase.h>
#include <Reasoners/RuleBasedReasoner.h>
#include <Strings/AiString.h>
#include <WeightFunctions/WeightValues.h>

#include <memory>
#include <string_view>

namespace Gaia::Core::Tests::Options
{
    using namespace Gaia::Core::Options;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Considerations::GroupConsideration;
    using Gaia::Core::Considerations::TuningConsideration;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Reasoners::RuleBasedReasoner;
    using Gaia::Core::Strings::AiString;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::LoadingSpecHelpers;
    using Helpers::MakeOwnedList;
    using Helpers::RecordingGroupConsideration;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;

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
            RuleBasedReasoner reasoner;
            reasoner.AddOption(std::move(ownedAssembled));
            reasoner.Enable();

            assembled.Calculate();

            CHECK(assembled.GetName() == patrolName);
            CHECK_MESSAGE(assembled.GetWeight() == 1.0f, "the default tuning is what makes a bare option selectable");
        }

        TEST_CASE_FIXTURE(ConsiderationAndActionOptionSpec, "CountsATuningInAGroupBuiltInCode")
        {
            // The group's constructor fills it before AddConsideration hands it to the option, which is when the option's
            // set records whether the group holds a Tuning.
            AiString patrolName = "Patrol";
            WeightValues tunedWeights(5.0f, 1.0f, WeightValues::NoRank);
            auto tuning = std::make_unique<TuningConsideration>(tunedWeights);
            auto group = std::make_unique<GroupConsideration>(MakeOwnedList<ConsiderationBase>(std::move(tuning)));

            auto ownedAssembled = std::make_unique<ConsiderationAndActionOption>(patrolName);
            ConsiderationAndActionOption& assembled = *ownedAssembled;
            assembled.AddConsideration(std::move(group));

            RuleBasedReasoner reasoner;
            reasoner.AddOption(std::move(ownedAssembled));
            reasoner.Enable();

            assembled.Calculate();

            CHECK_MESSAGE(assembled.GetWeight() == 5.0f, "a default tuning beside the group would make it 6");
        }

        TEST_CASE_FIXTURE(ConsiderationAndActionOptionSpec, "CountsATuningInsideAGroupAGameDerives")
        {
            // The group derives the group base and answers with Totals, so it reports the Tuning's values unchanged, and
            // the option's weight tells whether a default Tuning was added beside it.
            AiString patrolName = "Patrol";
            WeightValues tunedWeights(5.0f, 1.0f, WeightValues::NoRank);
            auto tuning = std::make_unique<TuningConsideration>(tunedWeights);
            auto group =
                std::make_unique<RecordingGroupConsideration>(MakeOwnedList<ConsiderationBase>(std::move(tuning)));

            auto ownedAssembled = std::make_unique<ConsiderationAndActionOption>(patrolName);
            ConsiderationAndActionOption& assembled = *ownedAssembled;
            assembled.AddConsideration(std::move(group));

            RuleBasedReasoner reasoner;
            reasoner.AddOption(std::move(ownedAssembled));
            reasoner.Enable();

            assembled.Calculate();

            CHECK_MESSAGE(assembled.GetWeight() == 5.0f, "a default tuning beside the game's group would make it 6");
        }

        TEST_CASE_FIXTURE(ConsiderationAndActionOptionSpec, "LoadsItsConsiderationsAndActions")
        {
            constexpr std::string_view snippet = "<Option Type=\"ConsiderationAndAction\" Name=\"Snipe\">\n"
                                                 "    <Consideration Type=\"Tuning\" Addend=\"2\"/>\n"
                                                 "    <Action Type=\"Pause\" Name=\"Hold\" Duration=\"1\"/>\n"
                                                 "</Option>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            AiString snipeName = "Snipe";
            ConsiderationAndActionOption loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetName() == snipeName);

            loaded.Calculate();

            CHECK_MESSAGE(loaded.GetWeight() == 2.0f, "the loaded tuning scores, so no default was added");
            CHECK_MESSAGE(loaded.IsDone() == true, "the pause has not started, so nothing is left to finish");
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(ConsiderationAndActionOptionSpec, "ScoresThroughTheDefaultTuningWhenNoneIsConfigured")
        {
            constexpr std::string_view snippet = "<Option Type=\"ConsiderationAndAction\" Name=\"Idle\"/>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ConsiderationAndActionOption loaded;

            CHECK(loaded.Init(creationData) == true);

            loaded.Calculate();

            CHECK_MESSAGE(loaded.GetWeight() == 1.0f, "the ensured default tuning contributes an addend of 1");
            CHECK(loaded.IsValid() == true);
        }

        TEST_CASE_FIXTURE(ConsiderationAndActionOptionSpec, "CountsATuningInsideAGroupAsItsOwn")
        {
            constexpr std::string_view snippet = "<Option Type=\"ConsiderationAndAction\" Name=\"Patrol\">\n"
                                                 "    <Consideration Type=\"Group\">\n"
                                                 "        <Consideration Type=\"Tuning\" Addend=\"5\"/>\n"
                                                 "    </Consideration>\n"
                                                 "</Option>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ConsiderationAndActionOption loaded;

            CHECK(loaded.Init(creationData) == true);

            loaded.Calculate();

            CHECK_MESSAGE(loaded.GetWeight() == 5.0f, "a default tuning beside the group would make it 6");
            CHECK_MESSAGE(loaded.GetConsiderations().size() == 1u, "the group alone, with no default beside it");
        }

        TEST_CASE_FIXTURE(ConsiderationAndActionOptionSpec, "CountsATuningTwoGroupsDeep")
        {
            constexpr std::string_view snippet = "<Option Type=\"ConsiderationAndAction\" Name=\"Patrol\">\n"
                                                 "    <Consideration Type=\"Group\">\n"
                                                 "        <Consideration Type=\"Group\">\n"
                                                 "            <Consideration Type=\"Tuning\" Addend=\"5\"/>\n"
                                                 "        </Consideration>\n"
                                                 "    </Consideration>\n"
                                                 "</Option>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ConsiderationAndActionOption loaded;

            CHECK(loaded.Init(creationData) == true);

            loaded.Calculate();

            CHECK_MESSAGE(loaded.GetWeight() == 5.0f, "a default tuning beside the outer group would make it 6");
        }

        TEST_CASE_FIXTURE(ConsiderationAndActionOptionSpec, "AddsTheDefaultBesideAnEmptyGroup")
        {
            // An empty group reports an addend of 0 and a multiplier of 1, so the option weighs 1 with the default and 0
            // without it.
            constexpr std::string_view snippet = "<Option Type=\"ConsiderationAndAction\" Name=\"Idle\">\n"
                                                 "    <Consideration Type=\"Group\"/>\n"
                                                 "</Option>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ConsiderationAndActionOption loaded;

            // Port: a REQUIRE, since the C# assert outside Assert.Multiple ends the test before the considerations are read.
            REQUIRE(loaded.Init(creationData) == true);

            loaded.Calculate();

            // Port only: the C# index throws on an empty list and ends the test, where a C++ index reads past it.
            REQUIRE(!loaded.GetConsiderations().empty());
            // Port: the cast is static, since the port has no RTTI and the first consideration loaded is the group.
            auto* group = static_cast<GroupConsideration*>(loaded.GetConsiderations()[0].get());

            CHECK_MESSAGE(loaded.GetWeight() == 1.0f, "the default's addend of 1 is the whole weight");
            // Port: Is.InstanceOf is the type name, since the port has no RTTI.
            CHECK_MESSAGE(loaded.GetConsiderations().back()->GetTypeName() == "TuningConsideration",
                          "the default after the group");
            CHECK(loaded.GetConsiderations().size() == 2u);
            CHECK_MESSAGE(group->GetConsiderations().empty(), "the group gains no default of its own");
        }

        TEST_CASE_FIXTURE(ConsiderationAndActionOptionSpec, "AddsTheDefaultBesideAGroupThatHoldsNoTuning")
        {
            // The group holds a consideration that is not a Tuning, so the test fails if any group that holds something
            // counts as holding a Tuning.
            constexpr std::string_view snippet = "<Option Type=\"ConsiderationAndAction\" Name=\"Watch\">\n"
                                                 "    <Consideration Type=\"Group\">\n"
                                                 "        <Consideration Type=\"ExecutionHistory\"/>\n"
                                                 "    </Consideration>\n"
                                                 "</Option>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ConsiderationAndActionOption loaded;

            // Port: a REQUIRE, since the C# assert outside Assert.Multiple ends the test before the considerations are read.
            REQUIRE(loaded.Init(creationData) == true);

            // Port only: the C# index throws on an empty list and ends the test, where a C++ index reads past it.
            REQUIRE(!loaded.GetConsiderations().empty());
            // Port: the cast is static, since the port has no RTTI and the first consideration loaded is the group.
            auto* group = static_cast<GroupConsideration*>(loaded.GetConsiderations()[0].get());

            // Port: Is.InstanceOf is the type name, since the port has no RTTI.
            CHECK_MESSAGE(loaded.GetConsiderations().back()->GetTypeName() == "TuningConsideration",
                          "the default after the group");
            CHECK(loaded.GetConsiderations().size() == 2u);
            CHECK((!group->GetConsiderations().empty() &&
                   group->GetConsiderations()[0]->GetTypeName() == "ExecutionHistoryConsideration"));
            CHECK_MESSAGE(group->GetConsiderations().size() == 1u, "the group gains no default of its own");
        }

        TEST_CASE_FIXTURE(ConsiderationAndActionOptionSpec, "RefusesANodeWithNoName")
        {
            constexpr std::string_view snippet = "<Option Type=\"ConsiderationAndAction\"/>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ConsiderationAndActionOption loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Option element has no Name attribute",
                  });
        }

        TEST_CASE_FIXTURE(ConsiderationAndActionOptionSpec, "RefusesElementsItDoesNotTake")
        {
            constexpr std::string_view snippet = "<Option Type=\"ConsiderationAndAction\" Name=\"Snipe\">\n"
                                                 "    <Reasoner Type=\"RuleBased\"/>\n"
                                                 "</Option>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            // The factory refuses the child before Init runs, so the test loads through the factory rather than calling
            // Init.
            std::unique_ptr<OptionBase> loaded;
            bool wasCreated = creationData.GetFactories().GetOptions().TryCreate(creationData, loaded);

            CHECK(wasCreated == false);
            CHECK(loaded == nullptr);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 2, the Option element does not take Reasoner elements",
                  });
        }

        TEST_CASE_FIXTURE(ConsiderationAndActionOptionSpec, "WarnsWhenItsFixedValuesCanNeverSelectIt")
        {
            // A permanent veto written in tuning is sometimes a deliberate off switch, so it loads with one warning. A
            // designer who meant the option to run then finds out at load rather than from a character standing still.
            constexpr std::string_view snippet = "<Option Type=\"ConsiderationAndAction\" Name=\"Disabled\">\n"
                                                 "    <Consideration Type=\"Tuning\" Multiplier=\"0\"/>\n"
                                                 "</Option>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ConsiderationAndActionOption loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Warning  Line 1, the Option element's fixed values sum to a weight of 0 or less, a reasoner that selects by weight can never select it",
                  });
        }

        TEST_CASE_FIXTURE(ConsiderationAndActionOptionSpec, "LoadsAGroupedVetoWithNoWarning")
        {
            // The warning that an option's fixed values can never select it reads only the option's own list. It stops at
            // the first consideration that is not a Tuning, so a veto written inside a group loads with no warning.
            constexpr std::string_view snippet = "<Option Type=\"ConsiderationAndAction\" Name=\"Disabled\">\n"
                                                 "    <Consideration Type=\"Group\">\n"
                                                 "        <Consideration Type=\"Tuning\" Multiplier=\"0\"/>\n"
                                                 "    </Consideration>\n"
                                                 "</Option>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ConsiderationAndActionOption loaded;

            CHECK(loaded.Init(creationData) == true);

            loaded.Calculate();

            CHECK_MESSAGE(loaded.GetWeight() == 0.0f, "the grouped veto still vetoes");
            CHECK(_logSink->GetEntries().empty());
        }
    }
}
