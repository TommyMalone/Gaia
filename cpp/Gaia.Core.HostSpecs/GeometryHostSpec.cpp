#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Blackboards/WorldBlackboard.h>
#include <Brains/Brain.h>
#include <Considerations/ConsiderationBase.h>
#include <Curves/Curve.h>
#include <Curves/CurveKeyframe.h>
#include <Entities/Actor.h>
#include <Entities/Contact.h>
#include <Entities/EntityBase.h>
#include <Factories/AiCreationData.h>
#include <Factories/ComponentDescription.h>
#include <Factories/ConceptualAbstraction.h>
#include <Factories/DescriptionBuilder.h>
#include <Factories/FactorySet.h>
#include <Factories/GaiaLoader.h>
#include <Factories/SlotDescription.h>
#include <Options/OptionBase.h>
#include <Reasoners/ReasonerBase.h>
#include <Regions/BoxRegion.h>
#include <Regions/CapsuleRegion.h>
#include <Regions/CircleRegion.h>
#include <Regions/ConvexHullRegion.h>
#include <Regions/PolygonRegion.h>
#include <Regions/PolygonRegionBase.h>
#include <Regions/RectangleRegion.h>
#include <Regions/RegionBase.h>
#include <Regions/SectorRegion.h>
#include <Regions/SphereRegion.h>
#include <Services/Random/FixedRandomSource.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Services/Time/ManualTimeSource.h>
#include <Spatial/Plane.h>
#include <Spatial/Rotation.h>
#include <Spatial/Transform.h>
#include <Spatial/Vector2.h>
#include <Spatial/Vector3.h>
#include <Specifications/SpecificationNode.h>
#include <Targets/ByNameTarget.h>
#include <Targets/PositionTarget.h>
#include <Targets/SelfTarget.h>
#include <Targets/TargetBase.h>
#include <WeightFunctions/WeightValues.h>

#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "Helpers/StandingStringTableSink.h"
#include "HostRecordAction.h"
#include "ListLogSink.h"

namespace Gaia::Core::HostSpecs
{
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Blackboards::WorldBlackboard;
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Curves::Curve;
    using Gaia::Core::Curves::CurveKeyframe;
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Entities::Contact;
    using Gaia::Core::Entities::EntityBase;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Factories::ComponentDescription;
    using Gaia::Core::Factories::ConceptualAbstraction;
    using Gaia::Core::Factories::DescriptionBuilder;
    using Gaia::Core::Factories::FactorySet;
    using Gaia::Core::Factories::GaiaLoader;
    using Gaia::Core::Factories::SlotDescription;
    using Gaia::Core::Regions::BoxRegion;
    using Gaia::Core::Regions::CapsuleRegion;
    using Gaia::Core::Regions::CircleRegion;
    using Gaia::Core::Regions::ConvexHullRegion;
    using Gaia::Core::Regions::PolygonRegion;
    using Gaia::Core::Regions::PolygonRegionBase;
    using Gaia::Core::Regions::RectangleRegion;
    using Gaia::Core::Regions::RegionBase;
    using Gaia::Core::Regions::SectorRegion;
    using Gaia::Core::Regions::SphereRegion;
    using Gaia::Core::Services::Random::FixedRandomSource;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Spatial::Plane;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Transform;
    using Gaia::Core::Spatial::Vector2;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Specifications::SpecificationNode;
    using Gaia::Core::Targets::ByNameTarget;
    using Gaia::Core::Targets::PositionTarget;
    using Gaia::Core::Targets::SelfTarget;
    using Gaia::Core::Targets::TargetBase;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::StandingStringTableSink;

    /// <summary>Proves that game code can build regions, targets and curves and query them through the public surface alone.</summary>
    /// <remarks>
    ///     A region is queried by the host, not by the library. The library fills no <see cref="Contact" /> list, so a
    ///     host tests each contact against a region itself and writes the ones inside to the blackboard entity list that a
    ///     configuration's <see cref="EntityExistsConsideration" /> reads.
    /// </remarks>
    // Port: a class, where the C# fixture has no set-up and no state, since its helper loads a brain whose region the test
    // reads after the helper returns. The fixture keeps what the helper makes alive, which the C# collector does.
    class GeometryHostSpec
    {
    protected:
        /// <summary>
        ///     Loads a brain whose one option holds a game consideration with the given Region element, through factories
        ///     that register the game's two shapes, and hands back the region the consideration built.
        /// </summary>
        /// <remarks>
        ///     A host builds a region from a file only inside a component of its own, since the creation data's constructor
        ///     is internal, so the consideration is what puts the region under a loaded parent.
        /// </remarks>
        // Port: not static, since what it makes is the fixture's, so that the region handed back outlives the call.
        RegionBase& LoadThroughAGameConsideration(std::string_view regionElement)
        {
            // Port: the sink, the list, the factories, the time source and the brain are added to the fixture's lists
            // and named by locals of the C# names, since the region handed back refers to them.
            ListLogSink& logSink = *_logSinks.emplace_back(std::make_unique<ListLogSink>());
            std::vector<std::string>& selections =
                *_selections.emplace_back(std::make_unique<std::vector<std::string>>());

            FactorySet& factories = *_factories.emplace_back(std::make_unique<FactorySet>());
            factories.GetRegions().Register(
                "Triangle", []() -> std::unique_ptr<RegionBase> { return std::make_unique<HostFootprintRegion>(); },
                HostFootprintRegion::Description());
            factories.GetRegions().Register(
                "UnitBall", []() -> std::unique_ptr<RegionBase> { return std::make_unique<HostUnitBallRegion>(); },
                HostUnitBallRegion::Description());
            factories.GetConsiderations().Register(
                "InRegion",
                []() -> std::unique_ptr<ConsiderationBase> { return std::make_unique<HostRegionConsideration>(); },
                HostRegionConsideration::Description());
            factories.GetActions().Register(
                "Record", [&selections]() -> std::unique_ptr<ActionBase>
                { return std::make_unique<HostRecordAction>(selections); },
                HostRecordAction::Description());

            // A master is supplied so the loader reports no rolled seed into the sink the test reads.
            // Port: the time source and the master the C# makes inline are named, the time source in the fixture, since
            // the brain refers to it.
            _timeSources.push_back(std::make_unique<ManualTimeSource>());
            FixedRandomSource masterSource(0.0f);
            GaiaLoader loader(factories, *_timeSources.back(), &masterSource, &logSink);

            // Port: the interpolated text is pieces joined by +.
            std::string configurationText = std::string("<Brain>\n"
                                                         "    <Reasoner Type=\"RuleBased\">\n"
                                                         "        <Option Type=\"ConsiderationAndAction\" Name=\"Hold\">\n"
                                                         "            <Consideration Type=\"InRegion\">\n") +
                                            std::string(regionElement) +
                                            "\n"
                                            "            </Consideration>\n"
                                            "            <Action Type=\"Record\" Name=\"Hold\"/>\n"
                                            "        </Option>\n"
                                            "    </Reasoner>\n"
                                            "</Brain>";

            // Port: the brain the C# declares inside the call as out Brain? brain is the fixture's, named by a reference.
            std::unique_ptr<Brain>& brain = _brains.emplace_back();
            bool isLoaded = loader.TryLoadBrain(configurationText, "regions.xml", brain);

            // Port: an assert outside Assert.Multiple, which ends the C# test when it fails, is a REQUIRE.
            REQUIRE(isLoaded == true);
            REQUIRE(logSink.GetEntries().empty());

            REQUIRE(brain != nullptr);
            REQUIRE(brain->GetRootReasoner() != nullptr);
            REQUIRE(brain->GetRootReasoner()->GetOptions().size() > 0);
            REQUIRE(brain->GetRootReasoner()->GetOptions()[0]->GetConsiderations().size() > 0);
            REQUIRE(brain->GetRootReasoner()->GetOptions()[0]->GetConsiderations()[0]->GetTypeName() ==
                    "HostRegionConsideration");
            // Port: the cast is static, since the port has no RTTI and the factory made a HostRegionConsideration.
            REQUIRE(static_cast<HostRegionConsideration&>(
                        *brain->GetRootReasoner()->GetOptions()[0]->GetConsiderations()[0])
                        .GetRegion() != nullptr);
            return *static_cast<HostRegionConsideration&>(
                        *brain->GetRootReasoner()->GetOptions()[0]->GetConsiderations()[0])
                        .GetRegion();
        }

        /// <summary>A game-defined consideration that builds one region from its Region child and reports neutral values.</summary>
        class HostRegionConsideration final : public ConsiderationBase
        {
        private:
            // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first
            // time one is read.
            struct StaticFields;

            // Port only: the shared StaticFields.
            static const StaticFields& GetStaticFields();

            static const DescriptionBuilder& Builder();

            /// <summary>Describes the Region child OnInit builds.</summary>
            static const SlotDescription& RegionSlot();

        public:
            /// <summary>Describes the consideration for the tests that register it.</summary>
            static const ComponentDescription& Description();

            /// <summary>The region built from the Region child.</summary>
            RegionBase* GetRegion() const
            {
                return _region.get();
            }

        private:
            /// <summary>The region built from the Region child.</summary>
            /// <remarks>Port: the consideration owns the region, and frees the one it held before.</remarks>
            void SetRegion(std::unique_ptr<RegionBase> value)
            {
                _region = std::move(value);
            }

        public:
            /// <inheritdoc />
            void Calculate() override
            {
                SetWeights(WeightValues::Neutral);
            }

        protected:
            /// <summary>Builds the Region child, which the factory has already held to one.</summary>
            bool OnInit(AiCreationData& creationData) override
            {
                for (const std::shared_ptr<SpecificationNode>& child : creationData.GetNode().GetChildren())
                {
                    // Port: the child's creation data is a named local, since TryCreate takes it by reference.
                    AiCreationData childData = creationData.ForChild(*child);
                    // Port only: the local the C# declares inside the call as out RegionBase? region.
                    std::unique_ptr<RegionBase> region;

                    if (!creationData.GetFactories().GetRegions().TryCreate(childData, region))
                    {
                        return false;
                    }

                    SetRegion(std::move(region));
                }

                return true;
            }

        public:
            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "HostRegionConsideration";
            }

        private:
            // Backing field of the auto-property above.
            std::unique_ptr<RegionBase> _region;
        };

        /// <summary>A game-defined footprint, which describes and loads its corners through the base.</summary>
        class HostFootprintRegion final : public PolygonRegionBase
        {
        private:
            // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first
            // time one is read.
            struct StaticFields;

            // Port only: the shared StaticFields.
            static const StaticFields& GetStaticFields();

        public:
            /// <summary>Describes the footprint for the tests that register it.</summary>
            static const ComponentDescription& Description();

        protected:
            /// <inheritdoc />
            bool OnInit(AiCreationData& creationData) override
            {
                return LoadFootprint(creationData);
            }

            /// <inheritdoc />
            bool IsInShape(Vector3 local) override
            {
                // Port only: the local the C# discards as out _.
                float height{};
                return IsInFootprint(InPlane(local, height));
            }

            /// <inheritdoc />
            bool TryGetRandomLocalPosition(Vector3& local) override
            {
                // Port only: the local the C# declares inside the call as out Vector2 point.
                Vector2 point;
                if (!TryGetRandomFootprintPoint(point))
                {
                    local = Vector3::Zero;

                    return false;
                }

                local = OutOfPlane(point, 0.0f);

                return true;
            }

        public:
            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "HostFootprintRegion";
            }
        };

        /// <summary>A game-defined ball of radius 1 in its own coordinates, which describes itself through the base alone.</summary>
        class HostUnitBallRegion final : public RegionBase
        {
        private:
            // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first
            // time one is read.
            struct StaticFields;

            // Port only: the shared StaticFields.
            static const StaticFields& GetStaticFields();

        public:
            /// <summary>Describes the ball for the tests that register it, with nothing of its own.</summary>
            static const ComponentDescription& Description();

        protected:
            /// <inheritdoc />
            bool IsInShape(Vector3 local) override
            {
                return local.GetSquaredMagnitude() <= 1.0f;
            }

            /// <inheritdoc />
            bool TryGetRandomLocalPosition(Vector3& local) override
            {
                Vector3 reach(1.0f, 1.0f, 1.0f);

                return TryRejectionSample(Vector3::Zero - reach, reach, local);
            }

        public:
            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "HostUnitBallRegion";
            }
        };

        /// <summary>
        ///     A game-defined target that overrides only TryGetPosition, answering the waypoint it was made with, or failing
        ///     when it was made with none.
        /// </summary>
        class HostWaypointTarget final : public TargetBase
        {
        private:
            std::optional<Vector3> _waypoint;

        public:
            /// <summary>Creates a target that answers the given waypoint, or fails every ask when it is null.</summary>
            explicit HostWaypointTarget(std::optional<Vector3> waypoint)
            {
                _waypoint = waypoint;
            }

            /// <inheritdoc />
            bool TryGetPosition(Vector3& position) override
            {
                position = _waypoint.value_or(Vector3::Zero);
                return _waypoint.has_value();
            }

            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "HostWaypointTarget";
            }
        };

        // Port only: what each call of LoadThroughAGameConsideration makes, kept until the fixture ends, so the region a
        // call hands back outlives the test's reads of it however many calls a test makes. The brains are declared last,
        // so they are freed before what they refer to, and the string table's sink is put back before the sinks the
        // loaders pointed it at are freed.
        std::vector<std::unique_ptr<ListLogSink>> _logSinks;
        StandingStringTableSink _standingSink;
        std::vector<std::unique_ptr<std::vector<std::string>>> _selections;
        std::vector<std::unique_ptr<FactorySet>> _factories;
        std::vector<std::unique_ptr<ManualTimeSource>> _timeSources;
        std::vector<std::unique_ptr<Brain>> _brains;
    };

    // Port only: the members of each nested class's StaticFields in C# order, each defined from the ones before it.
    struct GeometryHostSpec::HostRegionConsideration::StaticFields
    {
        DescriptionBuilder Builder = DescriptionBuilder(ConceptualAbstraction::Considerations, "Holds one region the game asks.");

        SlotDescription RegionSlot = Builder.Slot("Region", ConceptualAbstraction::Regions, 1, 1);

        ComponentDescription Description = Builder.Build();
    };

    const GeometryHostSpec::HostRegionConsideration::StaticFields&
    GeometryHostSpec::HostRegionConsideration::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& GeometryHostSpec::HostRegionConsideration::Builder()
    {
        return GetStaticFields().Builder;
    }

    const SlotDescription& GeometryHostSpec::HostRegionConsideration::RegionSlot()
    {
        return GetStaticFields().RegionSlot;
    }

    const ComponentDescription& GeometryHostSpec::HostRegionConsideration::Description()
    {
        return GetStaticFields().Description;
    }

    struct GeometryHostSpec::HostFootprintRegion::StaticFields
    {
        ComponentDescription Description = DescribeFootprint("A footprint of the game's own, which ignores height.").Build();
    };

    const GeometryHostSpec::HostFootprintRegion::StaticFields& GeometryHostSpec::HostFootprintRegion::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const ComponentDescription& GeometryHostSpec::HostFootprintRegion::Description()
    {
        return GetStaticFields().Description;
    }

    struct GeometryHostSpec::HostUnitBallRegion::StaticFields
    {
        ComponentDescription Description = DescribeShape("A ball of radius 1.").Build();
    };

    const GeometryHostSpec::HostUnitBallRegion::StaticFields& GeometryHostSpec::HostUnitBallRegion::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const ComponentDescription& GeometryHostSpec::HostUnitBallRegion::Description()
    {
        return GetStaticFields().Description;
    }

    TEST_SUITE("GeometryHostSpec")
    {
        TEST_CASE_FIXTURE(GeometryHostSpec, "BuildsARegionAndTellsAPositionInsideItFromOneOutside")
        {
            // Port: each object initializer is the constructor followed by the same setters in the same order, here and
            // below.
            CircleRegion killZone;
            killZone.SetOrigin(Vector3(0.0f, 0.0f, 150.0f));
            killZone.SetRadius(40.0f);

            CHECK(killZone.IsInRegion(Vector3(10.0f, 0.0f, 140.0f)) == true);
            CHECK(killZone.IsInRegion(Vector3(0.0f, 0.0f, 0.0f)) == false);
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "SamplesAPositionFromAHandBuiltRegion")
        {
            // Port: the source the C# makes inline is a named local declared before the region, since the game owns the
            // source a region draws from, here and below.
            Xoshiro128RandomSource randomSource(7);

            BoxRegion spawnArea;
            spawnArea.SetOrigin(Vector3(0.0f, 1.0f, 0.0f));
            spawnArea.SetExtents(Vector3(5.0f, 1.0f, 5.0f));
            spawnArea.SetRandomSource(randomSource);

            // Port only: the local the C# declares inside the assert as out Vector3 position.
            Vector3 position;

            CHECK(spawnArea.TryGetRandomPosition(position) == true);
            CHECK_MESSAGE(spawnArea.IsInRegion(position) == true, "what the region hands out is inside it");
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "TurnsAHandBuiltRegion")
        {
            // A corridor 50 long that runs along the world's X from the origin is a rectangle reaching 25 along its
            // forward, turned a quarter turn about its middle. Both points answer the other way with the turn left out.
            Vector3 center(25.0f, 0.0f, 0.0f);
            Vector2 extents(2.0f, 25.0f);

            RectangleRegion corridor(center, extents);
            corridor.SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));

            CHECK_MESSAGE(corridor.IsInRegion(Vector3(45.0f, 0.0f, 0.0f)) == true, "along the world's X once turned");
            CHECK_MESSAGE(corridor.IsInRegion(Vector3(25.0f, 0.0f, 20.0f)) == false, "where it would lie unturned");
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "BuildsABoxFromItsCenterAndExtents")
        {
            Vector3 center(0.0f, 1.0f, 0.0f);
            Vector3 extents(5.0f, 1.0f, 5.0f);

            BoxRegion spawnArea(center, extents);

            CHECK(spawnArea.GetOrigin() == center);
            CHECK(spawnArea.GetExtents() == extents);
            CHECK(spawnArea.IsInRegion(center) == true);
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "TurnsAHandBuiltBox")
        {
            // The box reaches 10 along its own right and 1 along its up and its forward. A quarter turn right swings its
            // length from the world's X onto the world's Z.
            Vector3 alongTheTurnedLength(0.0f, 1.0f, -8.0f);
            Vector3 alongTheUnturnedLength(8.0f, 1.0f, 0.0f);

            BoxRegion plank;
            plank.SetOrigin(Vector3(0.0f, 1.0f, 0.0f));
            plank.SetExtents(Vector3(10.0f, 1.0f, 1.0f));
            plank.SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));

            CHECK_MESSAGE(plank.IsInRegion(alongTheTurnedLength) == true, "along the world's Z once turned");
            CHECK_MESSAGE(plank.IsInRegion(alongTheUnturnedLength) == false, "where it would lie unturned");
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "TurnsAHandBuiltSector")
        {
            // A quarter turn right opens the sector along the world's X. (20, 0, 3) comes in 16.7 degrees left of its
            // forward, and (10, 0, 15) straight to its left, where the unturned sector would hold it straight ahead.
            Vector3 aheadOnceTurned(20.0f, 0.0f, 3.0f);
            Vector3 aheadUnturned(10.0f, 0.0f, 15.0f);

            SectorRegion fieldOfView;
            fieldOfView.SetOrigin(Vector3(10.0f, 0.0f, 0.0f));
            fieldOfView.SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));
            fieldOfView.SetAngle(60.0f);
            fieldOfView.SetRange(20.0f);
            fieldOfView.SetHalfHeight(1.5f);

            CHECK_MESSAGE(fieldOfView.IsInRegion(aheadOnceTurned) == true, "ahead along the world's X once turned");
            CHECK_MESSAGE(fieldOfView.IsInRegion(aheadUnturned) == false, "where it would lie ahead unturned");
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "LaysACapsuleAlongATiltedAxis")
        {
            // HalfHeight 5 and Radius 1 leave a segment reaching 4 from the middle. Pitched 45 degrees, the capsule's up
            // leans toward the world's Z. The point in the cap lies on that axis 4.53 from the middle.
            Vector3 inTheCapAlongTheTilt(0.0f, 3.2f, 3.2f);
            Vector3 straightAboveTheMiddle(0.0f, 4.9f, 0.0f);

            CapsuleRegion capsule;
            capsule.SetHalfHeight(5.0f);
            capsule.SetRadius(1.0f);
            capsule.SetRotation(Rotation::FromEulerAngles(45.0f, 0.0f, 0.0f));

            CHECK(capsule.IsInRegion(inTheCapAlongTheTilt) == true);
            CHECK_MESSAGE(capsule.IsInRegion(straightAboveTheMiddle) == false, "the upright capsule holds it");
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "TurnsAHullAfterItsPlanesAreAdded")
        {
            // A beam 10 long along its own X from its origin, 2 tall and 4 wide. It lies on one side of its origin, so the
            // direction of a turn shows. A quarter turn right swings its length onto the world's Z, where it runs from 0
            // to -10.
            const int sampleCount = 10;

            Vector3 towardNegativeX(-1.0f, 0.0f, 0.0f);
            Vector3 towardPositiveX(1.0f, 0.0f, 0.0f);
            Vector3 towardNegativeY(0.0f, -1.0f, 0.0f);
            Vector3 towardPositiveY(0.0f, 1.0f, 0.0f);
            Vector3 towardNegativeZ(0.0f, 0.0f, -1.0f);
            Vector3 towardPositiveZ(0.0f, 0.0f, 1.0f);

            Plane backEnd(towardNegativeX, 0.0f);
            Plane frontEnd(towardPositiveX, 10.0f);
            Plane underside(towardNegativeY, 1.0f);
            Plane topside(towardPositiveY, 1.0f);
            Plane leftSide(towardNegativeZ, 2.0f);
            Plane rightSide(towardPositiveZ, 2.0f);

            Xoshiro128RandomSource randomSource(7);

            ConvexHullRegion beam;
            beam.SetRandomSource(randomSource);
            beam.AddPlane(backEnd);
            beam.AddPlane(frontEnd);
            beam.AddPlane(underside);
            beam.AddPlane(topside);
            beam.AddPlane(leftSide);
            beam.AddPlane(rightSide);

            beam.SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));

            CHECK_MESSAGE(beam.IsInRegion(Vector3(0.0f, 0.0f, -5.0f)) == true, "along the world's Z once turned");
            CHECK_MESSAGE(beam.IsInRegion(Vector3(5.0f, 0.0f, 0.0f)) == false, "where it would lie unturned");
            CHECK_MESSAGE(beam.IsInRegion(Vector3(0.0f, 0.0f, 5.0f)) == false, "where a turn the other way would put it");

            for (int sampleIndex = 0; sampleIndex < sampleCount; sampleIndex++)
            {
                // Port only: the local the C# declares inside the assert as out Vector3 sample.
                Vector3 sample;

                CHECK(beam.TryGetRandomPosition(sample) == true);
                CHECK_MESSAGE(beam.IsInRegion(sample) == true,
                              ("sample " + std::to_string(sampleIndex) + " at " + sample.ToString() + " landed outside"));
            }
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "FollowsATargetThatHasTurned")
        {
            // The sentry faces the world's X, so a box 5 ahead of it along its own forward lies 5 along X from it. Carried
            // by the sentry's position alone, the box would lie 5 along the world's Z instead.
            Vector3 aheadOfTheSentry(105.0f, 0.0f, 0.0f);
            Vector3 whereThePositionAloneWouldPutIt(100.0f, 0.0f, 5.0f);

            Contact sentry;
            sentry.SetName("Sentry");
            sentry.SetPosition(Vector3(100.0f, 0.0f, 0.0f));
            sentry.SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));

            WorldBlackboard world;
            // Port only: the list the C# makes inline, named here since the store refers to it.
            std::vector<EntityBase*> contacts = {&sentry};
            world.SetEntityList("Contacts", contacts);

            // Port: the region owns the target, here and below.
            std::unique_ptr<ByNameTarget> sentryTarget = std::make_unique<ByNameTarget>();
            sentryTarget->SetDataStore(&world);
            sentryTarget->SetListName("Contacts");
            sentryTarget->SetEntityName("Sentry");

            BoxRegion aheadOfTheTarget;
            aheadOfTheTarget.SetOrigin(Vector3(0.0f, 0.0f, 5.0f));
            aheadOfTheTarget.SetExtents(Vector3(1.0f, 1.0f, 1.0f));
            aheadOfTheTarget.SetOriginTarget(std::move(sentryTarget));

            CHECK(aheadOfTheTarget.IsInRegion(aheadOfTheSentry) == true);
            CHECK(aheadOfTheTarget.IsInRegion(whereThePositionAloneWouldPutIt) == false);
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "KeepsItsOffsetFromATargetThatMovesAndTurns")
        {
            // The ball sits 10 ahead of the actor along the actor's forward. The actor then moves to (50, 0, 0) and turns a
            // quarter right, so its forward is the world's X and the ball's middle is at (60, 0, 0). Setting the ball's own
            // Origin 20 ahead moves the ball and not the actor. The radius is under 10, so a ball left on the actor holds
            // neither point.
            Vector3 tenAheadOfTheMovedActor(60.0f, 0.0f, 0.0f);
            Vector3 twentyAheadOfTheMovedActor(70.0f, 0.0f, 0.0f);
            Vector3 whereTheActorMovedTo(50.0f, 0.0f, 0.0f);

            Actor actor;
            std::unique_ptr<SelfTarget> self = std::make_unique<SelfTarget>();
            self->SetSelf(&actor);

            SphereRegion aheadOfTheActor;
            aheadOfTheActor.SetOrigin(Vector3(0.0f, 0.0f, 10.0f));
            aheadOfTheActor.SetRadius(1.0f);
            aheadOfTheActor.SetOriginTarget(std::move(self));

            actor.SetPosition(whereTheActorMovedTo);
            actor.SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));

            CHECK(aheadOfTheActor.IsInRegion(tenAheadOfTheMovedActor) == true);
            CHECK(aheadOfTheActor.IsInRegion(twentyAheadOfTheMovedActor) == false);

            aheadOfTheActor.SetOrigin(Vector3(0.0f, 0.0f, 20.0f));

            CHECK(aheadOfTheActor.IsInRegion(twentyAheadOfTheMovedActor) == true);
            CHECK(aheadOfTheActor.IsInRegion(tenAheadOfTheMovedActor) == false);
            CHECK_MESSAGE(actor.GetPosition() == whereTheActorMovedTo, "the shape's Origin leaves the actor as it was");
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "KeepsItsOwnOrientationUnderAnAbsoluteRotation")
        {
            // The actor has turned a quarter right, so the box 3 ahead of it sits at (3, 0, 0) either way. Turned with the
            // actor, the box's length of 2 lies along the world's Z. With AbsoluteRotation it lies along the world's X, as
            // the box's own Rotation has it, so the two points answer the other way round.
            Vector3 middleOfTheBox(3.0f, 0.0f, 0.0f);
            Vector3 alongTheWorldsX(4.8f, 0.0f, 0.0f);
            Vector3 alongTheWorldsZ(3.0f, 0.0f, 1.8f);

            Actor actor;
            actor.SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));
            std::unique_ptr<SelfTarget> self = std::make_unique<SelfTarget>();
            self->SetSelf(&actor);

            BoxRegion aheadOfTheActor;
            aheadOfTheActor.SetOrigin(Vector3(0.0f, 0.0f, 3.0f));
            aheadOfTheActor.SetExtents(Vector3(2.0f, 1.0f, 0.5f));
            aheadOfTheActor.SetOriginTarget(std::move(self));

            CHECK(aheadOfTheActor.IsInRegion(middleOfTheBox) == true);
            CHECK_MESSAGE(aheadOfTheActor.IsInRegion(alongTheWorldsZ) == true, "turned with the actor");
            CHECK(aheadOfTheActor.IsInRegion(alongTheWorldsX) == false);

            aheadOfTheActor.SetAbsoluteRotation(true);

            CHECK_MESSAGE(aheadOfTheActor.IsInRegion(middleOfTheBox) == true, "Origin still swings with the actor");
            CHECK_MESSAGE(aheadOfTheActor.IsInRegion(alongTheWorldsX) == true, "keeping its own orientation");
            CHECK(aheadOfTheActor.IsInRegion(alongTheWorldsZ) == false);
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "KeepsItsOwnSizeUnderAnAbsoluteScale")
        {
            // The actor is scaled by 3, so the ball of radius 1 around it reaches 3 while it stretches with the actor, and
            // 1 once AbsoluteScale keeps its own size.
            Vector3 twoFromTheActor(2.0f, 0.0f, 0.0f);

            Actor actor;
            actor.SetScale(Vector3(3.0f, 3.0f, 3.0f));
            std::unique_ptr<SelfTarget> self = std::make_unique<SelfTarget>();
            self->SetSelf(&actor);

            SphereRegion aroundTheActor;
            aroundTheActor.SetRadius(1.0f);
            aroundTheActor.SetOriginTarget(std::move(self));

            CHECK_MESSAGE(aroundTheActor.IsInRegion(twoFromTheActor) == true, "stretched with the actor");

            aroundTheActor.SetAbsoluteScale(true);

            CHECK_MESSAGE(aroundTheActor.IsInRegion(twoFromTheActor) == false, "keeping its own size");
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "StretchesItsOffsetUnderAnAbsoluteScale")
        {
            // AbsoluteScale keeps only the ball's own size, so its offset of 2 ahead of the actor still stretches to 6
            // with the actor's scale of 3. The ball of radius 1 then holds 6.5 ahead and not 8, which it would hold
            // stretched to radius 3, nor 2.5, where its offset would put it if the actor's scale were dropped.
            Vector3 halfPastTheMiddle(0.0f, 0.0f, 6.5f);
            Vector3 twoPastTheMiddle(0.0f, 0.0f, 8.0f);
            Vector3 whereTheUnstretchedOffsetIs(0.0f, 0.0f, 2.5f);

            Actor actor;
            actor.SetScale(Vector3(3.0f, 3.0f, 3.0f));
            std::unique_ptr<SelfTarget> self = std::make_unique<SelfTarget>();
            self->SetSelf(&actor);

            SphereRegion aheadOfTheActor;
            aheadOfTheActor.SetOrigin(Vector3(0.0f, 0.0f, 2.0f));
            aheadOfTheActor.SetRadius(1.0f);
            aheadOfTheActor.SetAbsoluteScale(true);
            aheadOfTheActor.SetOriginTarget(std::move(self));

            CHECK(aheadOfTheActor.IsInRegion(halfPastTheMiddle) == true);
            CHECK_MESSAGE(aheadOfTheActor.IsInRegion(twoPastTheMiddle) == false, "keeping its own size");
            CHECK_MESSAGE(aheadOfTheActor.IsInRegion(whereTheUnstretchedOffsetIs) == false,
                          "its offset stretched with the actor");
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "HoldsAMillimeterPastItsBoundaryOnAScaledTarget")
        {
            // Port: the two [TestCase] rows, each run in turn as actorsScale, halfAMillimeterPast and twoMillimetersPast.
            struct Row
            {
                float actorsScale;
                float halfAMillimeterPast;
                float twoMillimetersPast;
            };
            const Row rows[] = {{3.0f, 3.0005f, 3.002f}, {0.01f, 0.0105f, 0.012f}};

            for (const Row& row : rows)
            {
                float actorsScale = row.actorsScale;
                float halfAMillimeterPast = row.halfAMillimeterPast;
                float twoMillimetersPast = row.twoMillimetersPast;
                CAPTURE(actorsScale);
                CAPTURE(halfAMillimeterPast);
                CAPTURE(twoMillimetersPast);

                // The ball of radius 1 stretches with the actor to radius actorsScale in the world. The tolerance is 1
                // millimeter in the world whatever the actor's scale, so half a millimeter past the surface counts as inside
                // and two millimeters past as outside. Divided by the ball's own Scale alone, the tolerance would stretch with
                // the actor to 3 millimeters on the larger actor and shrink to a hundredth of one on the smaller.
                Actor actor;
                actor.SetScale(Vector3(actorsScale, actorsScale, actorsScale));
                std::unique_ptr<SelfTarget> self = std::make_unique<SelfTarget>();
                self->SetSelf(&actor);

                SphereRegion aroundTheActor;
                aroundTheActor.SetRadius(1.0f);
                aroundTheActor.SetOriginTarget(std::move(self));

                CHECK(aroundTheActor.IsInRegion(Vector3(halfAMillimeterPast, 0.0f, 0.0f)) == true);
                CHECK(aroundTheActor.IsInRegion(Vector3(twoMillimetersPast, 0.0f, 0.0f)) == false);
            }
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "TurnsWithItsTargetUnderAnAbsoluteScale")
        {
            // AbsoluteScale keeps the box's own size and nothing else, so the box still turns with the actor. Turned a
            // quarter right with it, the box's length of 2 lies along the world's Z.
            Vector3 alongTheWorldsZ(0.0f, 0.0f, 1.8f);
            Vector3 alongTheWorldsX(1.8f, 0.0f, 0.0f);

            Actor actor;
            actor.SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));
            std::unique_ptr<SelfTarget> self = std::make_unique<SelfTarget>();
            self->SetSelf(&actor);

            BoxRegion onTheActor;
            onTheActor.SetExtents(Vector3(2.0f, 1.0f, 0.5f));
            onTheActor.SetAbsoluteScale(true);
            onTheActor.SetOriginTarget(std::move(self));

            CHECK(onTheActor.IsInRegion(alongTheWorldsZ) == true);
            CHECK_MESSAGE(onTheActor.IsInRegion(alongTheWorldsX) == false, "where the box lies with its own turn kept");
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "StretchesWithItsTargetUnderAnAbsoluteRotation")
        {
            // AbsoluteRotation keeps the ball's own orientation and nothing else, so the ball of radius 1 still reaches 3
            // on an actor scaled by 3.
            Vector3 twoFromTheActor(2.0f, 0.0f, 0.0f);

            Actor actor;
            actor.SetScale(Vector3(3.0f, 3.0f, 3.0f));
            std::unique_ptr<SelfTarget> self = std::make_unique<SelfTarget>();
            self->SetSelf(&actor);

            SphereRegion aroundTheActor;
            aroundTheActor.SetRadius(1.0f);
            aroundTheActor.SetAbsoluteRotation(true);
            aroundTheActor.SetOriginTarget(std::move(self));

            CHECK(aroundTheActor.IsInRegion(twoFromTheActor) == true);
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "HoldsAMillimeterPastItsBoundaryInTheWorldUnderAnAbsoluteRotation")
        {
            // The actor has turned a quarter right and is scaled by 3. The box keeps its own turn, so its extents of (2, 1,
            // 0.5) lie along the world's axes, and stretches with the actor to 6 along X and 1.5 along Z. Its tolerance is
            // 1 millimeter in the world, as a box stretched with its target holds, so half a millimeter past an end or a
            // side is inside and two millimeters past is outside. Turned with the actor, its length would lie along the
            // world's Z and hold the last point.
            Vector3 halfAMillimeterPastItsEnd(6.0005f, 0.0f, 0.0f);
            Vector3 twoMillimetersPastItsEnd(6.002f, 0.0f, 0.0f);
            Vector3 halfAMillimeterPastItsSide(0.0f, 0.0f, 1.5005f);
            Vector3 twoMillimetersPastItsSide(0.0f, 0.0f, 1.502f);
            Vector3 whereItWouldLieTurnedWithTheActor(0.0f, 0.0f, 5.9f);

            Actor actor;
            actor.SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));
            actor.SetScale(Vector3(3.0f, 3.0f, 3.0f));
            std::unique_ptr<SelfTarget> self = std::make_unique<SelfTarget>();
            self->SetSelf(&actor);

            BoxRegion onTheActor;
            onTheActor.SetExtents(Vector3(2.0f, 1.0f, 0.5f));
            onTheActor.SetAbsoluteRotation(true);
            onTheActor.SetOriginTarget(std::move(self));

            CHECK(onTheActor.IsInRegion(halfAMillimeterPastItsEnd) == true);
            CHECK(onTheActor.IsInRegion(twoMillimetersPastItsEnd) == false);
            CHECK(onTheActor.IsInRegion(halfAMillimeterPastItsSide) == true);
            CHECK(onTheActor.IsInRegion(twoMillimetersPastItsSide) == false);
            CHECK_MESSAGE(onTheActor.IsInRegion(whereItWouldLieTurnedWithTheActor) == false, "keeping its own turn");
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "HoldsAMillimeterPastItsOwnBoundaryUnderAnAbsoluteScale")
        {
            // The actor has turned a quarter right and is scaled by 3. The box is turned a quarter right of its own inside
            // it, so it lies a half turn round in the world with its length of 2 along the world's X, where the actor's
            // turn alone would lay it along Z. It keeps its own size and its own tolerance, so half a millimeter past an
            // end or a side is inside and two millimeters past is outside. Stretched with the actor, it would hold the last
            // point.
            Vector3 halfAMillimeterPastItsEnd(2.0005f, 0.0f, 0.0f);
            Vector3 twoMillimetersPastItsEnd(2.002f, 0.0f, 0.0f);
            Vector3 halfAMillimeterPastItsSide(0.0f, 0.0f, 0.5005f);
            Vector3 twoMillimetersPastItsSide(0.0f, 0.0f, 0.502f);
            Vector3 whereItWouldReachStretchedWithTheActor(5.9f, 0.0f, 0.0f);

            Actor actor;
            actor.SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));
            actor.SetScale(Vector3(3.0f, 3.0f, 3.0f));
            std::unique_ptr<SelfTarget> self = std::make_unique<SelfTarget>();
            self->SetSelf(&actor);

            BoxRegion onTheActor;
            onTheActor.SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));
            onTheActor.SetExtents(Vector3(2.0f, 1.0f, 0.5f));
            onTheActor.SetAbsoluteScale(true);
            onTheActor.SetOriginTarget(std::move(self));

            CHECK(onTheActor.IsInRegion(halfAMillimeterPastItsEnd) == true);
            CHECK(onTheActor.IsInRegion(twoMillimetersPastItsEnd) == false);
            CHECK(onTheActor.IsInRegion(halfAMillimeterPastItsSide) == true);
            CHECK(onTheActor.IsInRegion(twoMillimetersPastItsSide) == false);
            CHECK_MESSAGE(onTheActor.IsInRegion(whereItWouldReachStretchedWithTheActor) == false, "keeping its own size");
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "KeepsItsOwnTurnAndSizeUnderBothAbsoluteFlags")
        {
            // The actor has turned a quarter right and is scaled by 3, so the box's offset of 3 ahead swings and stretches
            // to (9, 0, 0). Under both flags the box keeps its own turn and size there, its length of 2 along the world's X
            // and its depth of 0.5 along Z, and its own tolerance. Turned with the actor its length would lie along Z, and
            // stretched with it its depth would reach 1.5, either of which holds the last point.
            Vector3 halfAMillimeterPastItsEnd(11.0005f, 0.0f, 0.0f);
            Vector3 twoMillimetersPastItsEnd(11.002f, 0.0f, 0.0f);
            Vector3 halfAMillimeterPastItsSide(9.0f, 0.0f, 0.5005f);
            Vector3 twoMillimetersPastItsSide(9.0f, 0.0f, 0.502f);
            Vector3 whereItWouldReachTurnedOrStretched(9.0f, 0.0f, 1.4f);

            Actor actor;
            actor.SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));
            actor.SetScale(Vector3(3.0f, 3.0f, 3.0f));
            std::unique_ptr<SelfTarget> self = std::make_unique<SelfTarget>();
            self->SetSelf(&actor);

            BoxRegion aheadOfTheActor;
            aheadOfTheActor.SetOrigin(Vector3(0.0f, 0.0f, 3.0f));
            aheadOfTheActor.SetExtents(Vector3(2.0f, 1.0f, 0.5f));
            aheadOfTheActor.SetAbsoluteRotation(true);
            aheadOfTheActor.SetAbsoluteScale(true);
            aheadOfTheActor.SetOriginTarget(std::move(self));

            CHECK(aheadOfTheActor.IsInRegion(halfAMillimeterPastItsEnd) == true);
            CHECK(aheadOfTheActor.IsInRegion(twoMillimetersPastItsEnd) == false);
            CHECK(aheadOfTheActor.IsInRegion(halfAMillimeterPastItsSide) == true);
            CHECK(aheadOfTheActor.IsInRegion(twoMillimetersPastItsSide) == false);
            CHECK_MESSAGE(aheadOfTheActor.IsInRegion(whereItWouldReachTurnedOrStretched) == false,
                          "keeping its own turn and size");
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "ComposesAnUnevenlyScaledTargetAsUnrealDoes")
        {
            // The actor is stretched to twice its size along the world's X, and the cube of extents 1 inside it is turned
            // 45 degrees. The composition stretches the cube along its own axes, into a box of extents (2, 1, 1) turned 45
            // degrees, where an exact composition would shear it. The first point lies 0.85 along the stretched box's right
            // and on its middle plane, inside it and outside the sheared one. The second lies 1.77 along its forward,
            // outside it and inside the sheared one.
            Vector3 insideTheStretchedCube(1.2f, 0.0f, -1.2f);
            Vector3 insideTheShearedCube(2.5f, 0.0f, 0.0f);

            Actor actor;
            actor.SetScale(Vector3(2.0f, 1.0f, 1.0f));
            std::unique_ptr<SelfTarget> self = std::make_unique<SelfTarget>();
            self->SetSelf(&actor);

            BoxRegion turnedInsideTheActor;
            turnedInsideTheActor.SetExtents(Vector3(1.0f, 1.0f, 1.0f));
            turnedInsideTheActor.SetRotation(Rotation::FromEulerAngles(0.0f, 45.0f, 0.0f));
            turnedInsideTheActor.SetOriginTarget(std::move(self));

            CHECK(turnedInsideTheActor.IsInRegion(insideTheStretchedCube) == true);
            CHECK(turnedInsideTheActor.IsInRegion(insideTheShearedCube) == false);
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "MultipliesItsOwnScaleByTheScaleOfItsTarget")
        {
            // The ball's Radius of 1 is doubled by its own Scale and tripled by the actor's, so it reaches 6 from where the
            // actor stands. A ball that kept only the actor's scale would reach 3, and one that kept only its own would
            // reach 2, so the point 5.9 ahead lies inside only the composed ball, and the point 6.1 ahead lies outside it.
            Vector3 insideTheComposedReach(0.0f, 0.0f, 5.9f);
            Vector3 pastTheComposedReach(0.0f, 0.0f, 6.1f);

            Actor actor;
            actor.SetScale(Vector3(3.0f, 3.0f, 3.0f));
            std::unique_ptr<SelfTarget> self = std::make_unique<SelfTarget>();
            self->SetSelf(&actor);

            SphereRegion ballOnTheActor;
            ballOnTheActor.SetRadius(1.0f);
            ballOnTheActor.SetScale(Vector3(2.0f, 2.0f, 2.0f));
            ballOnTheActor.SetOriginTarget(std::move(self));

            CHECK(ballOnTheActor.IsInRegion(insideTheComposedReach) == true);
            CHECK(ballOnTheActor.IsInRegion(pastTheComposedReach) == false);
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "ContainsNothingOnATargetScaledToNothing")
        {
            // Each of the cube's planes faces along one of its axes. Scaled to nothing by the actor, a position far away
            // comes in with infinite coordinates, and the actor's own position with coordinates that are not a number.
            // Either way every plane's distance is not a number, which no plane rejects. The cube's own Scale is (1, 1, 1),
            // so only the scale composed with the actor's shows the zero.
            Vector3 farOutside(1000.0f, 1000.0f, 1000.0f);
            Vector3 whereTheActorStands(50.0f, 0.0f, 0.0f);

            Vector3 towardNegativeX(-1.0f, 0.0f, 0.0f);
            Vector3 towardPositiveX(1.0f, 0.0f, 0.0f);
            Vector3 towardNegativeY(0.0f, -1.0f, 0.0f);
            Vector3 towardPositiveY(0.0f, 1.0f, 0.0f);
            Vector3 towardNegativeZ(0.0f, 0.0f, -1.0f);
            Vector3 towardPositiveZ(0.0f, 0.0f, 1.0f);

            Plane leftWall(towardNegativeX, 1.0f);
            Plane rightWall(towardPositiveX, 1.0f);
            Plane floor(towardNegativeY, 1.0f);
            Plane ceiling(towardPositiveY, 1.0f);
            Plane nearWall(towardNegativeZ, 1.0f);
            Plane farWall(towardPositiveZ, 1.0f);

            Actor actor;
            actor.SetPosition(whereTheActorStands);
            actor.SetScale(Vector3(0.0f, 0.0f, 0.0f));
            std::unique_ptr<SelfTarget> self = std::make_unique<SelfTarget>();
            self->SetSelf(&actor);

            Xoshiro128RandomSource randomSource(7);

            ConvexHullRegion cube;
            cube.SetOriginTarget(std::move(self));
            cube.SetRandomSource(randomSource);
            cube.AddPlane(leftWall);
            cube.AddPlane(rightWall);
            cube.AddPlane(floor);
            cube.AddPlane(ceiling);
            cube.AddPlane(nearWall);
            cube.AddPlane(farWall);

            // Port only: the local the C# discards as out _.
            Vector3 discarded;

            CHECK(cube.IsInRegion(farOutside) == false);
            CHECK(cube.IsInRegion(whereTheActorStands) == false);
            CHECK(cube.TryGetRandomPosition(discarded) == false);
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "MirrorsItsTurnWithAFlippedTarget")
        {
            // A 2D game turns its enemy around by a Scale of (-1, 1, 1). The triangle is turned to stand in the world's XY,
            // the screen, with its apex at its Origin and its opening along the world's +X. Flipped with the enemy, it
            // opens along -X, ahead of the flipped enemy. A composition that mirrored the triangle's offset and kept its
            // turn would leave it opening behind the enemy, along +X.
            Vector3 aheadOfTheFlippedEnemy(6.0f, 2.0f, 0.0f);
            Vector3 behindTheFlippedEnemy(14.0f, 2.0f, 0.0f);

            Contact enemy;
            enemy.SetName("Enemy");
            enemy.SetPosition(Vector3(10.0f, 2.0f, 0.0f));
            enemy.SetScale(Vector3(-1.0f, 1.0f, 1.0f));

            WorldBlackboard world;
            // Port only: the list the C# makes inline, named here since the store refers to it.
            std::vector<EntityBase*> contacts = {&enemy};
            world.SetEntityList("Contacts", contacts);

            std::unique_ptr<ByNameTarget> enemyTarget = std::make_unique<ByNameTarget>();
            enemyTarget->SetDataStore(&world);
            enemyTarget->SetListName("Contacts");
            enemyTarget->SetEntityName("Enemy");

            PolygonRegion viewCone;
            viewCone.SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 90.0f));
            viewCone.SetOriginTarget(std::move(enemyTarget));
            viewCone.AddCorner(Vector2(0.0f, 0.0f));
            viewCone.AddCorner(Vector2(2.0f, 5.0f));
            viewCone.AddCorner(Vector2(-2.0f, 5.0f));

            CHECK(viewCone.IsInRegion(aheadOfTheFlippedEnemy) == true);
            CHECK_MESSAGE(viewCone.IsInRegion(behindTheFlippedEnemy) == false,
                          "where the triangle opens with its turn kept unmirrored");
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "LoadsTheCornersOfAGameDefinedFootprint")
        {
            // The footprint describes itself through DescribeFootprint and loads its corners through LoadFootprint, as the
            // shipped footprints do.
            const std::string_view region =
                "<Region Type=\"Triangle\">\n"
                "    <Corner Position=\"(0, 0)\"/>\n"
                "    <Corner Position=\"(10, 0)\"/>\n"
                "    <Corner Position=\"(0, 10)\"/>\n"
                "</Region>";

            RegionBase& loaded = LoadThroughAGameConsideration(region);

            // Port: Is.InstanceOf is the type name, since the port has no RTTI, here and below.
            CHECK(loaded.GetTypeName() == "HostFootprintRegion");
            CHECK(loaded.IsInRegion(Vector3(2.0f, 0.0f, 2.0f)) == true);
            CHECK_MESSAGE(loaded.IsInRegion(Vector3(9.0f, 0.0f, 9.0f)) == false, "beyond the diagonal edge");
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "LoadsTheTransformOfAGameDefinedShape")
        {
            // The ball describes itself through DescribeShape alone and writes no OnInit, so its Origin and Scale are the
            // base's reads. (11.5, 0, 0) comes in at 0.75 along its right and (12.5, 0, 0) at 1.25. With Scale unread,
            // (11.5, 0, 0) would come in at 1.5, and with Origin unread at 5.75.
            const std::string_view region = "<Region Type=\"UnitBall\" Origin=\"(10, 0, 0)\" Scale=\"(2, 2, 2)\"/>";

            RegionBase& loaded = LoadThroughAGameConsideration(region);

            CHECK(loaded.GetTypeName() == "HostUnitBallRegion");
            CHECK(loaded.IsInRegion(Vector3(11.5f, 0.0f, 0.0f)) == true);
            CHECK(loaded.IsInRegion(Vector3(12.5f, 0.0f, 0.0f)) == false);
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "ReadsBackThePositionAPositionTargetWasGiven")
        {
            Vector3 vantagePosition(3.0f, 10.0f, 4.0f);

            PositionTarget vantage;
            vantage.SetPosition(vantagePosition);

            // Port only: the local the C# declares inside the assert as out Vector3 position.
            Vector3 position;

            CHECK(vantage.TryGetPosition(position) == true);
            CHECK(position == vantagePosition);
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "ReadsATransformFromAGameTargetThatGivesOnlyAPosition")
        {
            // The target answers a position away from the world's origin, so a default that dropped it would fail here. The
            // answer is compared as a whole transform, so the scale of one is held as well as the identity.
            Vector3 rallyPoint(3.0f, 10.0f, 4.0f);
            HostWaypointTarget rally(rallyPoint);
            Transform unturnedAtTheRallyPoint(rallyPoint, Rotation::Identity);

            // Port only: the local the C# declares inside the assert as out Transform transform.
            Transform transform;

            CHECK(rally.TryGetTransform(transform) == true);
            CHECK(transform == unturnedAtTheRallyPoint);
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "FailsTheTransformWhereAGameTargetFailsThePosition")
        {
            HostWaypointTarget lost(std::nullopt);

            // Port only: the locals the C# discards as out _.
            Vector3 discardedPosition;
            Transform discardedTransform;

            CHECK(lost.TryGetPosition(discardedPosition) == false);
            CHECK(lost.TryGetTransform(discardedTransform) == false);
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "BuildsACurveByHand")
        {
            Curve response;
            response.AddKeyframe(CurveKeyframe(0.0f, 0.0f));
            response.AddKeyframe(CurveKeyframe(1.0f, 2.0f));
            response.SetLinearTangents();

            // Port: Within is the distance from the expected value held to the tolerance, here and below.
            CHECK(std::fabs(response.Evaluate(0.5f) - 1.0f) <= 0.0001f);
        }

        TEST_CASE_FIXTURE(GeometryHostSpec, "ReshapesACurveByHand")
        {
            // Raising the end and taking out the peak leaves a straight line from 0 to 4, once the tangents are set again.
            Curve response;
            response.AddKeyframe(CurveKeyframe(0.0f, 0.0f));
            response.AddKeyframe(CurveKeyframe(1.0f, 5.0f));
            response.AddKeyframe(CurveKeyframe(2.0f, 2.0f));
            response.SetLinearTangents();

            bool raised = response.SetKeyframe(CurveKeyframe(2.0f, 4.0f));
            bool removed = response.RemoveKeyframe(1.0f);
            response.SetLinearTangents();

            CHECK(raised == true);
            CHECK(removed == true);
            CHECK(response.GetKeyframes().size() == 2);
            CHECK(std::fabs(response.Evaluate(1.0f) - 2.0f) <= 0.0001f);
        }
    }
}
