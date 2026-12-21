#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Blackboards/BrainBlackboard.h>
#include <Brains/Brain.h>
#include <Entities/Actor.h>
#include <Entities/EntityBase.h>
#include <Factories/FactorySet.h>
#include <Factories/GaiaLoader.h>
#include <Services/Time/ManualTimeSource.h>
#include <Services/Time/Seconds.h>
#include <Spatial/Vector3.h>
#include <Specifications/SpecificationNode.h>

#include <memory>
#include <string>
#include <vector>

#include "Helpers/IntegrationFiles.h"
#include "Helpers/StandingStringTableSink.h"
#include "HostRecordAction.h"
#include "ListLogSink.h"

namespace Gaia::Core::HostSpecs
{
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Entities::EntityBase;
    using Gaia::Core::Factories::FactorySet;
    using Gaia::Core::Factories::GaiaLoader;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Services::Time::Seconds;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Specifications::SpecificationNode;
    using Helpers::IntegrationFiles;
    using Helpers::StandingStringTableSink;

    /// <summary>
    ///     Proves a host can swap a character's brain without the character losing what it knew, using only the public
    ///     surface. The document is parsed once and both brains load from the same root.
    /// </summary>
    /// <remarks>
    ///     A designer edits the file, the host builds a new brain, and the character carries on. The swapped-in brain is
    ///     loaded with the first brain's blackboard. On an empty blackboard every variable the file reads would be missing and
    ///     report neutral values, so the sniper's rule-based reasoner would select Retreat, its first option. Selecting Hide
    ///     therefore shows the swapped-in brain decided from values written before it existed.
    /// </remarks>
    TEST_SUITE("BrainSwapHostSpec")
    {
        TEST_CASE("SwapsABrainWithoutLosingWhatTheCharacterKnew")
        {
            ManualTimeSource timeSource;
            std::vector<std::string> selections;
            ListLogSink logSink;

            Actor sniper;
            sniper.SetName("Sniper");
            sniper.SetPosition(Vector3(0.0f, 10.0f, 0.0f));

            FactorySet factories;
            factories.GetActions().Register(
                "Record", [&selections]() -> std::unique_ptr<ActionBase>
                { return std::make_unique<HostRecordAction>(selections); },
                HostRecordAction::Description());

            // Port only: the sink the string table held before the loader points it at logSink, put back when the test
            // ends, before logSink is freed.
            StandingStringTableSink standingSink;

            // Port: the named argument logSink: is written positionally, after the default before it.
            GaiaLoader loader(factories, timeSource, nullptr, &logSink);

            std::string configurationText = IntegrationFiles::ReadAllText(IntegrationFiles::PathOf("sniper.xml"));

            // Port: the root and the brains the C# declares inside the calls as out are named locals declared before
            // them, and an assert outside Assert.Multiple, which ends the C# test when it fails, is a REQUIRE.
            std::shared_ptr<SpecificationNode> root;
            REQUIRE(loader.TryParse(configurationText, "sniper.xml", root) == true);

            // Port: the two lists the C# makes inline are named locals, since the game owns the lists it writes. They are
            // declared before the brains, so they outlive the blackboard that names them.
            std::vector<EntityBase*> targetsInKillZone;
            std::vector<EntityBase*> threatsOnRetreatRoute;

            // The first brain, and the knowledge the host's sensors write for it.
            std::unique_ptr<Brain> first;
            REQUIRE(loader.TryLoadBrain(*root, first, nullptr, &sniper) == true);

            Brain& original = *first;
            original.GetBlackboard().SetBool("IsUnderFire", false);
            original.GetBlackboard().SetEntityList("TargetsInKillZone", targetsInKillZone);
            original.GetBlackboard().SetEntityList("ThreatsOnRetreatRoute", threatsOnRetreatRoute);

            // The swap.
            // Port: the blackboard is handed over through the brain's share of it, GetBlackboardShare.
            std::unique_ptr<Brain> second;
            REQUIRE(loader.TryLoadBrain(*root, second, nullptr, &sniper, original.GetBlackboardShare()) == true);

            Brain& swapped = *second;
            sniper.SetBrain(&swapped);
            swapped.Enable();

            timeSource.Advance(Seconds(1.0f));
            sniper.Update();

            CHECK_MESSAGE(&swapped.GetBlackboard() == &original.GetBlackboard(),
                          "the character kept its blackboard across the swap");
            CHECK_MESSAGE((selections == std::vector<std::string>{"Hide"}),
                          "the swapped-in brain decides from what was already known");
        }
    }
}
