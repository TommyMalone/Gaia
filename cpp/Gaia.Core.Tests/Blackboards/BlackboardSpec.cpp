#include <doctest.h>

#include <Blackboards/BrainBlackboard.h>
#include <Blackboards/WorldBlackboard.h>
#include <Strings/AiString.h>

namespace Gaia::Core::Tests::Blackboards
{
    using namespace Gaia::Core::Blackboards;
    using Gaia::Core::Strings::AiString;

    /// <summary>Covers what separates the two kinds of blackboard, which is who can see what.</summary>
    /// <remarks>
    ///     Both are data stores and how a store holds values is covered in <see cref="DataStoreBaseSpec" />, so what is
    ///     asserted here is scope. One character's values stay its own, and the two scopes do not collide when they use the
    ///     same name.
    /// </remarks>
    class BlackboardSpec
    {
    public:
        BlackboardSpec()
        {
            BuildBlackboards();
        }

        void BuildBlackboards()
        {
            // Port: the three blackboards C# makes anew here are members, made with the fixture, and doctest makes a
            // new fixture for each test.
        }

    protected:
        WorldBlackboard _worldBlackboard;

        BrainBlackboard _firstBrainBlackboard;
        BrainBlackboard _secondBrainBlackboard;
    };

    TEST_SUITE("BlackboardSpec")
    {
        TEST_CASE_FIXTURE(BlackboardSpec, "KeepsOneCharactersValuesFromAnother")
        {
            // Two characters can believe different things about the same target under the same name, since each writes to
            // a blackboard of its own.
            _firstBrainBlackboard.SetFloat("TargetDistance", 50.0f);
            _secondBrainBlackboard.SetFloat("TargetDistance", 300.0f);

            float firstDistance{};
            float secondDistance{};

            CHECK(_firstBrainBlackboard.TryGetFloat("TargetDistance", firstDistance) == true);
            CHECK(firstDistance == 50.0f);

            CHECK(_secondBrainBlackboard.TryGetFloat("TargetDistance", secondDistance) == true);
            CHECK(secondDistance == 300.0f);
        }

        TEST_CASE_FIXTURE(BlackboardSpec, "KnowsNothingOfANameOnlyAnotherCharacterWrote")
        {
            _firstBrainBlackboard.SetFloat("TargetDistance", 50.0f);

            CHECK(_secondBrainBlackboard.Contains("TargetDistance") == false);
        }

        TEST_CASE_FIXTURE(BlackboardSpec, "KeepsTheWorldAndACharacterApartWhenTheyUseTheSameName")
        {
            // The two scopes are separate stores, so a name means whatever its own scope says it means.
            _worldBlackboard.SetString("Alert", "None");
            _firstBrainBlackboard.SetString("Alert", "ThreatNearby");

            AiString worldAlert;
            AiString brainAlert;

            CHECK(_worldBlackboard.TryGetString("Alert", worldAlert) == true);
            CHECK(worldAlert.GetText() == "None");

            CHECK(_firstBrainBlackboard.TryGetString("Alert", brainAlert) == true);
            CHECK(brainAlert.GetText() == "ThreatNearby");
        }

        TEST_CASE_FIXTURE(BlackboardSpec, "ShowsEveryHolderWhatWasWrittenToTheWorld")
        {
            // Nothing here enforces that there is only one WorldBlackboard. Handing the same instance to everyone is the
            // host's job, and this records what that provides.
            WorldBlackboard& sharedByAnotherComponent = _worldBlackboard;

            _worldBlackboard.SetBool("IsRaining", true);

            bool isRaining{};

            CHECK(sharedByAnotherComponent.TryGetBool("IsRaining", isRaining) == true);
            CHECK(isRaining == true);
        }
    }
}
