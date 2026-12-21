#include <memory>
#include <string_view>
#include <vector>

#include <doctest.h>

#include <Blackboards/BrainBlackboard.h>
#include <Blackboards/WorldBlackboard.h>
#include <Entities/Actor.h>
#include <Entities/Contact.h>
#include <Entities/EntityBase.h>
#include <Factories/AiCreationData.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubEntity.h>
#include <Spatial/Rotation.h>
#include <Spatial/Transform.h>
#include <Spatial/Vector3.h>
#include <Strings/AiString.h>
#include <Targets/ByNameTarget.h>
#include <Targets/PositionTarget.h>
#include <Targets/SelfTarget.h>
#include <Targets/TargetBase.h>

namespace Gaia::Core::Tests::Targets
{
    using namespace Gaia::Core::Targets;
    using Gaia::Core::Blackboards::BrainBlackboard;
    using Gaia::Core::Blackboards::WorldBlackboard;
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Entities::Contact;
    using Gaia::Core::Entities::EntityBase;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Transform;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Strings::AiString;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;
    using Helpers::StubEntity;

    /// <summary>Covers the three targets, and the distinction between having an entity and being able to find one.</summary>
    /// <remarks>
    ///     A <see cref="ByNameTarget" /> looks its entity up in a named list on a <see cref="BrainBlackboard" />, which
    ///     stands in for the chapter's list of contacts. The list the fixture builds holds a stub, since nothing here depends
    ///     on which kind of entity is found.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.5</seealso>
    class TargetSpec
    {
    public:
        TargetSpec()
        {
            BuildTargets();
        }

        void BuildTargets()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _blackboard = std::make_unique<BrainBlackboard>();

            _sniperPosition = Vector3(5.0f, 0.0f, 5.0f);
            _fixedPosition = Vector3(1.0f, 2.0f, 3.0f);
            _lookoutPosition = Vector3(10.0f, 0.0f, 20.0f);

            _sniper = std::make_unique<Actor>();
            _sniper->SetName("Sniper");
            _sniper->SetPosition(_sniperPosition);
            _selfTarget = std::make_unique<SelfTarget>();
            _selfTarget->SetSelf(_sniper.get());

            _positionTarget = std::make_unique<PositionTarget>();
            _positionTarget->SetPosition(_fixedPosition);

            _lookout = std::make_unique<StubEntity>("Lookout");
            _lookout->SetPosition(_lookoutPosition);
            _contacts = {_lookout.get()};
            _blackboard->SetEntityList("Contacts", _contacts);

            _byNameTarget = std::make_unique<ByNameTarget>();
            _byNameTarget->SetDataStore(_blackboard.get());
            _byNameTarget->SetListName("Contacts");
            _byNameTarget->SetEntityName("Lookout");
        }

    protected:
        std::unique_ptr<RecordingLogSink> _logSink;

        std::unique_ptr<BrainBlackboard> _blackboard;

        Vector3 _sniperPosition;
        Vector3 _fixedPosition;
        Vector3 _lookoutPosition;

        std::unique_ptr<Actor> _sniper;
        std::unique_ptr<SelfTarget> _selfTarget;

        std::unique_ptr<PositionTarget> _positionTarget;

        std::unique_ptr<StubEntity> _lookout;
        std::vector<EntityBase*> _contacts;

        std::unique_ptr<ByNameTarget> _byNameTarget;
    };

    TEST_SUITE("TargetSpec")
    {
        TEST_CASE_FIXTURE(TargetSpec, "ReportsTheConfiguredPositionFromAPositionTarget")
        {
            Vector3 found;
            CHECK(_positionTarget->TryGetPosition(found) == true);
            CHECK(found == _fixedPosition);
        }

        TEST_CASE_FIXTURE(TargetSpec, "NeverHasAnEntityOnAPositionTarget")
        {
            // A position is always valid and never an entity, so a component that needs an entity can tell up front that
            // this target will never supply one.
            CHECK(_positionTarget->HasEntity() == false);
            CHECK(_positionTarget->GetEntity() == nullptr);
            CHECK(_positionTarget->IsValid() == true);
        }

        TEST_CASE_FIXTURE(TargetSpec, "ReportsNoTurnFromAPositionTarget")
        {
            // Compared as a whole transform, so the scale of one is held as well as the identity.
            Transform unturnedAtTheFixedPosition(_fixedPosition, Rotation::Identity);

            Transform found;
            CHECK(_positionTarget->TryGetTransform(found) == true);
            CHECK(found == unturnedAtTheFixedPosition);
        }

        TEST_CASE_FIXTURE(TargetSpec, "ReportsTheActorFromASelfTarget")
        {
            Vector3 found;
            CHECK(_selfTarget->HasEntity() == true);
            CHECK(_selfTarget->GetEntity() == _sniper.get());
            CHECK(_selfTarget->IsValid() == true);
            CHECK(_selfTarget->TryGetPosition(found) == true);
            CHECK(found == _sniperPosition);
        }

        TEST_CASE_FIXTURE(TargetSpec, "FollowsTheActorAsItMoves")
        {
            _sniper->SetPosition(Vector3(1.0f, 0.0f, 0.0f));
            Vector3 first;
            _selfTarget->TryGetPosition(first);

            _sniper->SetPosition(Vector3(2.0f, 0.0f, 0.0f));
            Vector3 second;
            _selfTarget->TryGetPosition(second);

            CHECK(first.GetX() == 1.0f);
            CHECK(second.GetX() == 2.0f);
        }

        TEST_CASE_FIXTURE(TargetSpec, "ReportsTheActorsFacingFromASelfTarget")
        {
            Rotation quarterTurnRight = Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f);
            _sniper->SetRotation(quarterTurnRight);

            Transform found;
            CHECK(_selfTarget->TryGetTransform(found) == true);
            CHECK(found.GetOrigin() == _sniperPosition);
            CHECK(found.GetRotation() == quarterTurnRight);
        }

        TEST_CASE_FIXTURE(TargetSpec, "ReportsTheActorsScaleFromASelfTarget")
        {
            Vector3 twiceAsTall(1.0f, 2.0f, 1.0f);
            _sniper->SetScale(twiceAsTall);

            Transform found;
            CHECK(_selfTarget->TryGetTransform(found) == true);
            CHECK(found.GetScale() == twiceAsTall);
        }

        TEST_CASE_FIXTURE(TargetSpec, "IsInvalidAsASelfTargetWithNoActor")
        {
            _selfTarget->SetSelf(nullptr);

            Vector3 position;
            CHECK(_selfTarget->HasEntity() == true);
            CHECK(_selfTarget->IsValid() == false);
            CHECK(_selfTarget->TryGetPosition(position) == false);
        }

        TEST_CASE_FIXTURE(TargetSpec, "FindsAnEntityByName")
        {
            Vector3 found;
            CHECK(_byNameTarget->HasEntity() == true);
            CHECK(_byNameTarget->IsValid() == true);
            CHECK(_byNameTarget->GetEntity() == _lookout.get());
            CHECK(_byNameTarget->TryGetPosition(found) == true);
            CHECK(found == _lookoutPosition);
        }

        TEST_CASE_FIXTURE(TargetSpec, "ReportsTheEntitysFacingFromAByNameTarget")
        {
            Vector3 scoutPosition(-4.0f, 0.0f, 12.0f);
            Rotation quarterTurnLeft = Rotation::FromEulerAngles(0.0f, -90.0f, 0.0f);
            Contact scout;
            scout.SetName("Scout");
            scout.SetPosition(scoutPosition);
            scout.SetRotation(quarterTurnLeft);
            _contacts.push_back(&scout);
            _byNameTarget->SetEntityName("Scout");

            Transform found;
            CHECK(_byNameTarget->TryGetTransform(found) == true);
            CHECK(found.GetOrigin() == scoutPosition);
            CHECK(found.GetRotation() == quarterTurnLeft);
        }

        TEST_CASE_FIXTURE(TargetSpec, "ReportsTheEntitysScaleFromAByNameTarget")
        {
            Vector3 halfAsWide(0.5f, 1.0f, 1.0f);
            Contact scout;
            scout.SetName("Scout");
            scout.SetScale(halfAsWide);
            _contacts.push_back(&scout);
            _byNameTarget->SetEntityName("Scout");

            Transform found;
            CHECK(_byNameTarget->TryGetTransform(found) == true);
            CHECK(found.GetScale() == halfAsWide);
        }

        TEST_CASE_FIXTURE(TargetSpec, "MatchesNamesRegardlessOfCase")
        {
            _byNameTarget->SetEntityName("LOOKOUT");

            CHECK(_byNameTarget->GetEntity() == _lookout.get());
        }

        TEST_CASE_FIXTURE(TargetSpec, "StillHasAnEntityWhenItCannotFindOne")
        {
            // This is the distinction Listing 8.5 draws. The target is the kind that has an entity, and no entity by that
            // name exists right now.
            _byNameTarget->SetEntityName("Officer");

            Vector3 position;
            CHECK(_byNameTarget->HasEntity() == true);
            CHECK(_byNameTarget->IsValid() == false);
            CHECK(_byNameTarget->GetEntity() == nullptr);
            CHECK(_byNameTarget->TryGetPosition(position) == false);
        }

        TEST_CASE_FIXTURE(TargetSpec, "SkipsAnEntityThatIsNoLongerValid")
        {
            _lookout->SetIsValid(false);

            CHECK(_byNameTarget->IsValid() == false);
            CHECK(_byNameTarget->GetEntity() == nullptr);
        }

        TEST_CASE_FIXTURE(TargetSpec, "LooksTheEntityUpAgainOnEveryAsk")
        {
            // An entity can leave the list or be replaced under the same name, so nothing is cached.
            CHECK(_byNameTarget->GetEntity() == _lookout.get());

            StubEntity replacement("Lookout");
            _contacts.clear();
            _contacts.push_back(&replacement);

            CHECK(_byNameTarget->GetEntity() == &replacement);
        }

        TEST_CASE_FIXTURE(TargetSpec, "IsInvalidWithNoListToSearch")
        {
            _byNameTarget->SetListName("Threats");

            Vector3 position;
            CHECK(_byNameTarget->IsValid() == false);
            CHECK(_byNameTarget->TryGetPosition(position) == false);
        }

        TEST_CASE_FIXTURE(TargetSpec, "IsInvalidWithNoStoreToSearch")
        {
            ByNameTarget target;
            target.SetListName("Contacts");
            target.SetEntityName("Lookout");

            CHECK(target.IsValid() == false);
        }

        TEST_CASE_FIXTURE(TargetSpec, "ReportsTheSamePositionFromBothQuestions")
        {
            TargetBase* shippedTargets[] = {_selfTarget.get(), _byNameTarget.get(), _positionTarget.get()};

            for (TargetBase* target : shippedTargets)
            {
                Vector3 position;
                target->TryGetPosition(position);
                Transform transform;
                target->TryGetTransform(transform);

                CHECK_MESSAGE(transform.GetOrigin() == position, target->GetTypeName());
            }
        }

        TEST_CASE_FIXTURE(TargetSpec, "FailsBothQuestionsTogether")
        {
            _selfTarget->SetSelf(nullptr);
            _byNameTarget->SetEntityName("Officer");

            Vector3 position;
            Transform transform;
            CHECK(_selfTarget->TryGetPosition(position) == false);
            CHECK(_selfTarget->TryGetTransform(transform) == false);
            CHECK(_byNameTarget->TryGetPosition(position) == false);
            CHECK(_byNameTarget->TryGetTransform(transform) == false);
        }

        TEST_CASE_FIXTURE(TargetSpec, "LoadsAFixedPositionFromItsAttribute")
        {
            constexpr std::string_view snippet = "<Target Type=\"Position\" Position=\"(1, 2, 3)\"/>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            PositionTarget loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetPosition() == Vector3(1.0f, 2.0f, 3.0f));
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(TargetSpec, "LoadsSelfFromTheCreationData")
        {
            constexpr std::string_view snippet = "<Target Type=\"Self\"/>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            Actor sniper;
            sniper.SetName("Sniper");
            creationData.SetSelf(&sniper);

            SelfTarget loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetSelf() == &sniper);
        }

        TEST_CASE_FIXTURE(TargetSpec, "LoadsAByNameLookupWithItsStore")
        {
            constexpr std::string_view snippet =
                "<Target Type=\"ByName\" List=\"Actors\" Entity=\"Officer\" Store=\"World\"/>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            WorldBlackboard worldBlackboard;
            creationData.SetWorldBlackboard(&worldBlackboard);

            AiString actorsName = "Actors";
            AiString officerName = "Officer";
            ByNameTarget loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetDataStore() == &worldBlackboard);
            CHECK(loaded.GetListName() == actorsName);
            CHECK(loaded.GetEntityName() == officerName);
        }

        TEST_CASE_FIXTURE(TargetSpec, "ReadsTheStoreInAnyCasing")
        {
            constexpr std::string_view snippet =
                "<Target Type=\"ByName\" List=\"Actors\" Entity=\"Officer\" Store=\"world\"/>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            WorldBlackboard worldBlackboard;
            creationData.SetWorldBlackboard(&worldBlackboard);

            ByNameTarget loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetDataStore() == &worldBlackboard);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(TargetSpec, "RefusesAByNameLookupMissingItsList")
        {
            constexpr std::string_view snippet = "<Target Type=\"ByName\" Entity=\"Officer\"/>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ByNameTarget loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Target element has no List attribute",
                  });
        }

        TEST_CASE_FIXTURE(TargetSpec, "RefusesAByNameTargetWhoseStoreNamesNeitherBlackboard")
        {
            constexpr std::string_view snippet =
                "<Target Type=\"ByName\" List=\"Actors\" Entity=\"Officer\" Store=\"Nowhere\"/>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ByNameTarget loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Target element's Store is not Brain or World, it reads \"Nowhere\"",
                  });
        }
    }
}
