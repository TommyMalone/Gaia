#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Brains/Brain.h>
#include <Considerations/ConsiderationBase.h>
#include <Entities/Actor.h>
#include <Entities/Contact.h>
#include <Entities/EntityBase.h>
#include <Entities/Threat.h>
#include <Helpers/AssertRecorder.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordAction.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubConsideration.h>
#include <Helpers/StubEntity.h>
#include <Helpers/StubOption.h>
#include <Reasoners/DualUtilityReasoner.h>
#include <Spatial/Rotation.h>
#include <Spatial/Vector3.h>
#include <Strings/AiString.h>

#include <cmath>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

namespace Gaia::Core::Tests::Entities
{
    using namespace Gaia::Core::Entities;
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Reasoners::DualUtilityReasoner;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Strings::AiString;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::MakeOwnedList;
    using Helpers::RecordAction;
    using Helpers::StubConsideration;
    using Helpers::StubEntity;
    using Helpers::StubOption;
    using StringList = std::vector<std::string>;

    /// <summary>Covers the three kinds of entity, and what separates each from a bare data store with a position.</summary>
    /// <remarks>
    ///     An actor may or may not have a brain, a contact is one character's belief rather than the truth, and a threat
    ///     outlives whatever caused it. How an entity holds values is covered in <see cref="DataStoreBaseSpec" />.
    /// </remarks>
    // Port: the brains' reasoners are DualUtilityReasoners, since RuleBasedReasoner is not in the pilot. Each test runs
    // one option, always valid or always vetoed, which both reasoners select alike.
    class EntitySpec
    {
    public:
        EntitySpec()
        {
            BuildEntities();
        }

        void BuildEntities()
        {
            _executed = std::make_unique<StringList>();

            auto action = std::make_unique<RecordAction>("Idle", *_executed, false);
            auto option = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(),
                                                       MakeOwnedList<ActionBase>(std::move(action)));

            auto reasoner = std::make_unique<DualUtilityReasoner>();
            reasoner->AddOption(std::move(option));

            _brain = std::make_unique<Brain>();
            _brain->SetRootReasoner(std::move(reasoner));

            _guard = std::make_unique<Actor>();
            _guard->SetName("Guard");
            _guard->SetBrain(_brain.get());

            // A player with no brain, and a shooter whose round has landed somewhere other than where it was fired from.
            _player = std::make_unique<Actor>();
            _player->SetName("Player");

            _impactPosition = Vector3(4.0f, 0.0f, 9.0f);
            _shooterPosition = Vector3(100.0f, 0.0f, 100.0f);
            _shooter = std::make_unique<StubEntity>("Shooter");
            _shooter->SetPosition(_shooterPosition);
        }

    protected:
        std::unique_ptr<StringList> _executed;

        std::unique_ptr<Brain> _brain;
        std::unique_ptr<Actor> _guard;
        std::unique_ptr<Actor> _player;

        Vector3 _impactPosition;
        Vector3 _shooterPosition;
        std::unique_ptr<StubEntity> _shooter;
    };

    TEST_SUITE("EntitySpec")
    {
        TEST_CASE_FIXTURE(EntitySpec, "CarriesAFacingAsAnyEntity")
        {
            // A quarter turn to the left about the up axis. A quaternion stores half its rotation angle, so the sine and
            // cosine here are taken at 45 degrees rather than 90.
            float halfAngle = std::numbers::pi_v<float> / 4.0f;
            Rotation facingLeft(0.0f, -std::sin(halfAngle), 0.0f, std::cos(halfAngle));

            Contact guardsContactForPlayer;
            guardsContactForPlayer.SetName("Player");
            guardsContactForPlayer.SetRotation(facingLeft);

            CHECK(guardsContactForPlayer.GetRotation() == facingLeft);
        }

        TEST_CASE_FIXTURE(EntitySpec, "FacesForwardUntilTold")
        {
            Threat explosion;

            CHECK(explosion.GetRotation() == Rotation::Identity);
        }

        TEST_CASE_FIXTURE(EntitySpec, "CarriesAScaleAsAnyEntity")
        {
            Vector3 twiceAsTall(1.0f, 2.0f, 1.0f);

            Contact guardsContactForPlayer;
            guardsContactForPlayer.SetName("Player");
            guardsContactForPlayer.SetScale(twiceAsTall);

            CHECK(guardsContactForPlayer.GetScale() == twiceAsTall);
        }

        TEST_CASE_FIXTURE(EntitySpec, "KeepsItsAuthoredSizeUntilTold")
        {
            Vector3 authoredSize(1.0f, 1.0f, 1.0f);
            Threat explosion;

            CHECK(explosion.GetScale() == authoredSize);
        }

        TEST_CASE_FIXTURE(EntitySpec, "RunsItsBrainWhenUpdated")
        {
            _brain->Enable();

            _guard->Update();

            CHECK(*_executed == StringList{"Idle.Select", "Idle.Update"});
        }

        TEST_CASE_FIXTURE(EntitySpec, "DoesNothingWhenUpdatedWithNoBrain")
        {
            // A player's actor may have no brain at all, and the game still updates every actor the same way.
            CHECK_NO_ASSERTS(_player->Update());
        }

        TEST_CASE_FIXTURE(EntitySpec, "DoesNothingWhenUpdatedWhileItsBrainIsDisabled")
        {
            // A character that switches between AI and player control keeps its brain but disables it.
            _brain->Enable();
            _brain->Disable();

            _executed->clear();

            _guard->Update();

            CHECK(_executed->empty());
        }

        TEST_CASE_FIXTURE(EntitySpec, "LetsAContactDisagreeWithTheActorItDescribes")
        {
            // The stolen uniform. The player is a rebel who has put on a garrison uniform. The player's actor records the
            // truth, the guard's contact for the player records what the guard was fooled into believing, and the guard
            // acts on its own contact.
            _player->SetString("Side", "Rebel");

            Contact guardsContactForPlayer;
            guardsContactForPlayer.SetName("Player");
            guardsContactForPlayer.SetString("Side", "Garrison");

            std::vector<EntityBase*> contacts = {&guardsContactForPlayer};
            _brain->GetBlackboard().SetEntityList("Contacts", contacts);

            AiString actualSide;
            std::vector<EntityBase*>* believed = nullptr;
            AiString believedSide;

            CHECK(_player->TryGetString("Side", actualSide) == true);
            CHECK(actualSide.GetText() == "Rebel");

            CHECK(_brain->GetBlackboard().TryGetEntityList("Contacts", believed) == true);
            CHECK((*believed)[0]->TryGetString("Side", believedSide) == true);
            CHECK(believedSide.GetText() == "Garrison");
        }

        TEST_CASE_FIXTURE(EntitySpec, "KeepsOneCharactersContactsFromAnother")
        {
            // Two guards each keep their own contact for the same player, and each believes something different. Fooling
            // one does not fool the other, so each guard still acts on its own belief.
            Contact firstGuardsContact;
            firstGuardsContact.SetName("Player");
            firstGuardsContact.SetString("Side", "Garrison");

            Contact secondGuardsContact;
            secondGuardsContact.SetName("Player");
            secondGuardsContact.SetString("Side", "Rebel");

            Brain secondGuardsBrain;

            std::vector<EntityBase*> firstGuardsContacts = {&firstGuardsContact};
            std::vector<EntityBase*> secondGuardsContacts = {&secondGuardsContact};

            _brain->GetBlackboard().SetEntityList("Contacts", firstGuardsContacts);
            secondGuardsBrain.GetBlackboard().SetEntityList("Contacts", secondGuardsContacts);

            std::vector<EntityBase*>* first = nullptr;
            AiString firstBelieved;
            std::vector<EntityBase*>* second = nullptr;
            AiString secondBelieved;

            CHECK(_brain->GetBlackboard().TryGetEntityList("Contacts", first) == true);
            CHECK((*first)[0]->TryGetString("Side", firstBelieved) == true);
            CHECK(firstBelieved.GetText() == "Garrison");

            CHECK(secondGuardsBrain.GetBlackboard().TryGetEntityList("Contacts", second) == true);
            CHECK((*second)[0]->TryGetString("Side", secondBelieved) == true);
            CHECK(secondBelieved.GetText() == "Rebel");
        }

        TEST_CASE_FIXTURE(EntitySpec, "LetsAThreatHaveNoSource")
        {
            // An explosion is a position the character should react to, with nothing behind it.
            Threat explosion;
            explosion.SetName("Explosion");
            explosion.SetPosition(_impactPosition);

            CHECK(explosion.GetSource() == nullptr);
            CHECK(explosion.HasValidSource() == false);
            CHECK(explosion.IsValid() == true);
            CHECK(explosion.GetPosition() == _impactPosition);
        }

        TEST_CASE_FIXTURE(EntitySpec, "KeepsAThreatValidAfterItsSourceIsInvalidated")
        {
            // The shooter has left the character's awareness, but the impact is still something to react to.
            Threat bulletImpact;
            bulletImpact.SetName("Impact");
            bulletImpact.SetSource(_shooter.get());
            bulletImpact.SetPosition(_impactPosition);

            _shooter->SetIsValid(false);

            CHECK(bulletImpact.HasValidSource() == false);
            CHECK(bulletImpact.IsValid() == true);
        }

        TEST_CASE_FIXTURE(EntitySpec, "KeepsAThreatsPositionApartFromItsSources")
        {
            // Where a round landed is not where it was fired from.
            Threat bulletImpact;
            bulletImpact.SetName("Impact");
            bulletImpact.SetSource(_shooter.get());
            bulletImpact.SetPosition(_impactPosition);

            CHECK(bulletImpact.HasValidSource() == true);
            CHECK(bulletImpact.GetPosition() == _impactPosition);
            CHECK(bulletImpact.GetSource()->GetPosition() == _shooterPosition);
        }

        TEST_CASE_FIXTURE(EntitySpec, "RunsOnlyWhatItsBrainsReasonerSelects")
        {
            // Update runs the brain's root reasoner, which selects only an option whose weight is above 0, so a vetoed
            // option is never run.
            auto veto = std::make_unique<StubConsideration>(WeightValues::Vetoed);
            auto vetoedAction = std::make_unique<RecordAction>("Vetoed", *_executed, false);
            auto vetoedOption = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(veto)),
                                                             MakeOwnedList<ActionBase>(std::move(vetoedAction)));

            auto reasoner = std::make_unique<DualUtilityReasoner>();
            reasoner->AddOption(std::move(vetoedOption));

            Brain brain;
            brain.SetRootReasoner(std::move(reasoner));
            Actor actor;
            actor.SetBrain(&brain);

            brain.Enable();
            actor.Update();

            CHECK(_executed->empty());
        }
    }
}
