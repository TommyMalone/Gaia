#include <cmath>
#include <memory>
#include <numbers>
#include <string>
#include <string_view>
#include <vector>

#include <doctest.h>

#include <Entities/Actor.h>
#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Regions/RegionBase.h>
#include <Regions/SectorRegion.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Spatial/MathHelpers.h>
#include <Spatial/Rotation.h>
#include <Spatial/Vector2.h>
#include <Spatial/Vector3.h>

#include "Helpers/LoadingSpecHelpers.h"
#include "Helpers/RecordingLogSink.h"
#include "Helpers/SpecSupport.h"
#include "Regions/RegionSpecHelpers.h"

namespace Gaia::Core::Tests::Regions
{
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Regions::RegionBase;
    using Gaia::Core::Regions::SectorRegion;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Spatial::MathHelpers;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Vector2;
    using Gaia::Core::Spatial::Vector3;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;

    /// <summary>Covers <see cref="SectorRegion" />.</summary>
    /// <remarks>
    ///     Every point that decides an angle in a test of the opening lies to one side of the sector's forward or past
    ///     one edge, so a sector opened along its right, a half-angle read as the whole width or radians read as degrees fails
    ///     at least one test.
    /// </remarks>
    class SectorRegionSpec
    {
    public:
        SectorRegionSpec()
        {
            BuildRegion();
        }

        void BuildRegion()
        {
            _logSink = std::make_unique<RecordingLogSink>();

            // Port only: the source the C# makes with new in the sector's initializer, which the fixture owns, since
            // the sector only refers to it.
            _randomSource = std::make_unique<Xoshiro128RandomSource>(12345);

            _sector = std::make_unique<SectorRegion>();
            _sector->SetAngle(60.0f);
            _sector->SetRange(20.0f);
            _sector->SetHalfHeight(1.5f);
            _sector->SetRandomSource(*_randomSource);
        }

    protected:
        /// <summary>The direction of the fixture's right side from its Origin, in its plane, 30 degrees right of forward.</summary>
        /// <remarks>
        ///     Port: reached through a function holding it as a local static, since its sine and cosine cannot be taken
        ///     before any code runs.
        /// </remarks>
        static const Vector2& AlongTheRightSide()
        {
            static const Vector2 alongTheRightSide(std::sin(std::numbers::pi_v<float> / 6.0f),
                                                   std::cos(std::numbers::pi_v<float> / 6.0f));
            return alongTheRightSide;
        }

        std::unique_ptr<RecordingLogSink> _logSink;

        // Port only: the source the sector draws from, owned here.
        std::unique_ptr<Xoshiro128RandomSource> _randomSource;

        std::unique_ptr<SectorRegion> _sector;
    };

    TEST_SUITE("SectorRegionSpec")
    {
        TEST_CASE_FIXTURE(SectorRegionSpec, "OpensAlongItsForwardAcrossItsWholeAngle")
        {
            // (-5, 0, 10) is 26.6 degrees left of forward and (8, 0, 10) 38.7 degrees right. Opened along its right, the
            // sector puts the first 116.6 degrees off its axis. With the cosine of the whole Angle it opens 60 degrees to
            // either side, and with 30 taken as radians 81.1, and both hold the second.
            Vector3 leftOfForward(-5.0f, 0.0f, 10.0f);
            Vector3 pastTheRightEdge(8.0f, 0.0f, 10.0f);

            CHECK(_sector->IsInRegion(leftOfForward) == true);
            CHECK(_sector->IsInRegion(pastTheRightEdge) == false);
        }

        TEST_CASE_FIXTURE(SectorRegionSpec, "OpensBehindItsOriginWhenWiderThanAHalfTurn")
        {
            // At 270 the sector opens 135 degrees to either side. (-5, 0, -1) is 101.3 degrees left of forward, behind
            // Origin, which the form for an opening of at most a half turn never holds. (1, 0, -5) is 168.7 degrees right.
            SectorRegion wide;
            wide.SetAngle(270.0f);
            wide.SetRange(10.0f);
            wide.SetHalfHeight(1.0f);
            Vector3 behindAndLeft(-5.0f, 0.0f, -1.0f);
            Vector3 pastTheRightEdgeBehind(1.0f, 0.0f, -5.0f);

            CHECK(wide.IsInRegion(behindAndLeft) == true);
            CHECK(wide.IsInRegion(pastTheRightEdgeBehind) == false);
        }

        TEST_CASE_FIXTURE(SectorRegionSpec, "HoldsTheWholeDiscAtThreeHundredAndSixtyDegrees")
        {
            SectorRegion whole;
            whole.SetAngle(360.0f);
            whole.SetRange(10.0f);
            whole.SetHalfHeight(1.0f);
            Vector3 ahead(0.0f, 0.0f, 5.0f);
            Vector3 straightBehind(0.0f, 0.0f, -5.0f);
            Vector3 behindAndLeft(-3.0f, 0.0f, -4.0f);
            Vector3 pastItsRange(0.0f, 0.0f, -10.5f);

            CHECK(whole.IsInRegion(ahead) == true);
            CHECK(whole.IsInRegion(straightBehind) == true);
            CHECK(whole.IsInRegion(behindAndLeft) == true);
            CHECK(whole.IsInRegion(pastItsRange) == false);
        }

        TEST_CASE_FIXTURE(SectorRegionSpec, "MeasuresItsRangeFromItsOriginInItsPlane")
        {
            // (0, 4, 19.8) is 19.8 from Origin in the plane and 20.2 in three dimensions. (10, 0, 18) is 29.1 degrees right
            // and 18 ahead, inside the width and inside the design's wedge 20 deep, but 20.6 from Origin.
            _sector->SetHalfHeight(5.0f);

            Vector3 aboveThePlaneWithinRange(0.0f, 4.0f, 19.8f);
            Vector3 onTheFarEdge(0.0f, 0.0f, 20.0f);
            Vector3 pastTheArc(10.0f, 0.0f, 18.0f);

            CHECK(_sector->IsInRegion(aboveThePlaneWithinRange) == true);
            CHECK_MESSAGE(_sector->IsInRegion(onTheFarEdge) == true, "the far edge counts as inside");
            CHECK(_sector->IsInRegion(pastTheArc) == false);
        }

        TEST_CASE_FIXTURE(SectorRegionSpec, "StopsAHalfHeightEitherSideOfItsPlane")
        {
            _sector->SetOrigin(Vector3(0.0f, 1.5f, 0.0f));

            Vector3 belowThePlane(0.0f, 0.2f, 10.0f);
            Vector3 aboveTheTop(0.0f, 3.2f, 10.0f);
            Vector3 belowTheBottom(0.0f, -0.2f, 10.0f);

            CHECK(_sector->IsInRegion(belowThePlane) == true);
            CHECK(_sector->IsInRegion(aboveTheTop) == false);
            CHECK(_sector->IsInRegion(belowTheBottom) == false);
        }

        TEST_CASE_FIXTURE(SectorRegionSpec, "ReadsANegativeHalfHeightAsItsSize")
        {
            Vector3 belowThePlane(0.0f, 0.5f, 10.0f);

            _sector->SetOrigin(Vector3(0.0f, 1.5f, 0.0f));
            _sector->SetHalfHeight(-1.5f);

            CHECK_MESSAGE(_sector->IsInRegion(belowThePlane) == true, "a HalfHeight of -1.5 stored as given holds nothing");
            CHECK(_sector->GetHalfHeight() == 1.5f);
        }

        TEST_CASE_FIXTURE(SectorRegionSpec, "LoadsAHalfHeightOfZeroAsTheCylinderDoes")
        {
            constexpr std::string_view snippet =
                "<Region Type=\"Sector\" Origin=\"(0, 1.5, 0)\" Angle=\"60\" Range=\"20\" HalfHeight=\"0\"/>";
            Vector3 inThePlane(0.0f, 1.5f, 10.0f);
            Vector3 aboveThePlane(0.0f, 1.6f, 10.0f);
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            // Port only: the local the C# declares inside the call as out RegionBase? loaded.
            std::unique_ptr<RegionBase> loaded;
            bool wasCreated = creationData.GetFactories().GetRegions().TryCreate(creationData, loaded);

            CHECK(wasCreated == true);
            CHECK((loaded != nullptr && loaded->IsInRegion(inThePlane)) == true);
            CHECK((loaded != nullptr && loaded->IsInRegion(aboveThePlane) == false));
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(SectorRegionSpec, "ContainsItsBoundaryFarFromTheWorldsOriginOnceTurned")
        {
            // Three points on its top and three on its bottom, and at each of the bottom, the plane and the top, three on
            // the far arc, three up each straight side and the apex, where the two straight sides meet.
            std::vector<Vector3> onTheBoundary = {
                Vector3(0.0f, 1.5f, 10.0f),  Vector3(-3.0f, 1.5f, 12.0f),  Vector3(2.5f, 1.5f, 6.0f),
                Vector3(0.0f, -1.5f, 10.0f), Vector3(-3.0f, -1.5f, 12.0f), Vector3(2.5f, -1.5f, 6.0f),
            };

            for (float height : {-1.5f, 0.0f, 1.5f})
            {
                for (float degreesOffForward : {-25.0f, 0.0f, 25.0f})
                {
                    float radians = degreesOffForward * MathHelpers::DegreesToRadians;

                    onTheBoundary.push_back(Vector3(20.0f * std::sin(radians), height, 20.0f * std::cos(radians)));
                }

                for (float alongTheSide : {5.0f, 12.0f, 19.0f})
                {
                    Vector2 onTheRightSide = AlongTheRightSide() * alongTheSide;

                    onTheBoundary.push_back(Vector3(onTheRightSide.GetX(), height, onTheRightSide.GetY()));
                    onTheBoundary.push_back(Vector3(-onTheRightSide.GetX(), height, onTheRightSide.GetY()));
                }

                onTheBoundary.push_back(Vector3(0.0f, height, 0.0f));
            }

            RegionSpecHelpers::AssertItsBoundaryHoldsFarFromTheWorldsOrigin(*_sector, onTheBoundary);
        }

        TEST_CASE_FIXTURE(SectorRegionSpec, "HoldsItsBoundaryWithinAMillimeter")
        {
            // Each straight side's way out is square to it in the plane, and the apex's is straight back from Origin, where
            // the nearest point of either side is the apex itself.
            Vector3 up(0.0f, 1.0f, 0.0f);
            Vector3 down(0.0f, -1.0f, 0.0f);
            Vector3 forward(0.0f, 0.0f, 1.0f);
            Vector3 back(0.0f, 0.0f, -1.0f);
            Vector3 onTheRightSide(AlongTheRightSide().GetX() * 10.0f, 0.0f, AlongTheRightSide().GetY() * 10.0f);
            Vector3 onTheLeftSide(-onTheRightSide.GetX(), 0.0f, onTheRightSide.GetZ());
            Vector3 outOfTheRightSide(AlongTheRightSide().GetY(), 0.0f, -AlongTheRightSide().GetX());
            Vector3 outOfTheLeftSide(-outOfTheRightSide.GetX(), 0.0f, outOfTheRightSide.GetZ());

            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_sector, Vector3(0.0f, 1.5f, 10.0f), up);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_sector, Vector3(0.0f, -1.5f, 10.0f), down);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_sector, forward * 20.0f, forward);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_sector, onTheRightSide, outOfTheRightSide);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_sector, onTheLeftSide, outOfTheLeftSide);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_sector, Vector3::Zero, back);
        }

        TEST_CASE_FIXTURE(SectorRegionSpec, "HoldsAPositionExactlyTheTolerancePastItsArcOrAFace")
        {
            // Port: the three [TestCase] rows, each run in turn as x, y and z. Each row starts with BuildRegion, as
            // NUnit runs SetUp before each row.
            struct Row
            {
                float x;
                float y;
                float z;
            };
            const Row rows[] = {{0.0f, 0.0f, 20.0f + 0.001f}, {0.0f, 1.5f + 0.001f, 10.0f}, {0.0f, 0.0f, -0.001f}};

            for (const Row& row : rows)
            {
                float x = row.x;
                float y = row.y;
                float z = row.z;
                CAPTURE(x);
                CAPTURE(y);
                CAPTURE(z);

                BuildRegion();

                // At the world's origin and unturned, a position comes into the sector's own coordinates unchanged. Each case
                // lies exactly the tolerance past the far arc, the top, or the apex where the two straight sides meet, so only
                // an inclusive comparison holds it.
                Vector3 exactlyTheTolerancePast(x, y, z);

                CHECK(_sector->IsInRegion(exactlyTheTolerancePast) == true);
            }
        }

        TEST_CASE_FIXTURE(SectorRegionSpec, "HoldsItsBoundaryWithinAMillimeterInTheWorldAtAnyScale")
        {
            // Port: the three [TestCase] rows, each run in turn as scaleX, scaleY and scaleZ. Each row starts with
            // BuildRegion, as NUnit runs SetUp before each row.
            struct Row
            {
                float scaleX;
                float scaleY;
                float scaleZ;
            };
            const Row rows[] = {{100.0f, 100.0f, 100.0f}, {0.01f, 0.01f, 0.01f}, {8.0f, 0.5f, 2.0f}};

            for (const Row& row : rows)
            {
                float scaleX = row.scaleX;
                float scaleY = row.scaleY;
                float scaleZ = row.scaleZ;
                CAPTURE(scaleX);
                CAPTURE(scaleY);
                CAPTURE(scaleZ);

                BuildRegion();

                // The top and the bottom take the tolerance along local Y. The far arc and the straight sides mix local X and
                // Z, so they take the tolerance along the axis with the smaller scale, Z where the two differ here, and the far
                // arc and the apex are measured along Z. The Range of 5 keeps the arc within 500 meters of Origin at the
                // largest scale, as the cylinder's radius does.
                Vector3 up(0.0f, 1.0f, 0.0f);
                Vector3 down(0.0f, -1.0f, 0.0f);
                Vector3 forward(0.0f, 0.0f, 1.0f);
                Vector3 back(0.0f, 0.0f, -1.0f);

                _sector->SetRange(5.0f);
                _sector->SetRotation(RegionSpecHelpers::AwkwardTurn());
                _sector->SetScale(Vector3(scaleX, scaleY, scaleZ));

                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_sector, Vector3(0.0f, 1.5f, 3.0f),
                                                                                      up);
                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_sector, Vector3(0.0f, -1.5f, 3.0f),
                                                                                      down);
                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_sector, forward * 5.0f, forward);
                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_sector, Vector3::Zero, back);
            }
        }

        TEST_CASE_FIXTURE(SectorRegionSpec, "SamplesInsideItselfOnceTurned")
        {
            _sector->SetOrigin(Vector3(10.0f, 0.0f, 0.0f));
            _sector->SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));

            RegionSpecHelpers::AssertEverySampleLandsInside(*_sector);
        }

        TEST_CASE_FIXTURE(SectorRegionSpec, "SpreadsItsSamplesEvenlyThroughItsVolume")
        {
            // A quarter of the slice's area lies within 5 of Origin, half of it to the left of forward, and half of its
            // volume below its plane. A pick without the square root puts half its samples within 5, a turn from 0 to the
            // whole Angle puts none to the left, and a height from 0 to HalfHeight puts none below. Each window is about
            // five spreads of 2,000 samples either side of the fraction expected.
            const int sampleCount = 2000;

            // Port only: the source the C# makes with new in the initializer, named here since the sector only refers
            // to it.
            Xoshiro128RandomSource seededSource(12345);
            SectorRegion quarter;
            quarter.SetAngle(90.0f);
            quarter.SetRange(10.0f);
            quarter.SetHalfHeight(2.0f);
            quarter.SetRandomSource(seededSource);
            int withinFive = 0;
            int toTheLeft = 0;
            int belowThePlane = 0;

            for (int sampleIndex = 0; sampleIndex < sampleCount; sampleIndex++)
            {
                // Port only: the local the C# declares inside the call as out Vector3 position.
                Vector3 position;
                quarter.TryGetRandomPosition(position);

                withinFive += position.GetX() * position.GetX() + position.GetZ() * position.GetZ() <= 25.0f ? 1 : 0;
                toTheLeft += position.GetX() < 0.0f ? 1 : 0;
                belowThePlane += position.GetY() < 0.0f ? 1 : 0;
            }

            // Port: each share is taken into a local, since Is.InRange compares the one value with both bounds.
            float withinFiveShare = static_cast<float>(withinFive) / static_cast<float>(sampleCount);
            float toTheLeftShare = static_cast<float>(toTheLeft) / static_cast<float>(sampleCount);
            float belowThePlaneShare = static_cast<float>(belowThePlane) / static_cast<float>(sampleCount);
            CHECK_MESSAGE((withinFiveShare >= 0.2f && withinFiveShare <= 0.3f), "within 5 of Origin in the plane");
            CHECK_MESSAGE((toTheLeftShare >= 0.4f && toTheLeftShare <= 0.6f), "to the left of forward");
            CHECK_MESSAGE((belowThePlaneShare >= 0.4f && belowThePlaneShare <= 0.6f), "below the plane");
        }

        TEST_CASE_FIXTURE(SectorRegionSpec, "LoadsAFieldOfViewThatFollowsItsTarget")
        {
            // The design's wedge as a sector. The actor stands at (100, 0, 0) turned a quarter right, so the sector
            // opens along the world's X from (100, 1.5, 0). (110, 0.2, 4) comes in 21.8 degrees left of forward and 1.3
            // below the plane, and (105, 1, -8) 58 degrees right. With the actor's turn ignored, the first would come
            // in 68.2 degrees right, outside.
            constexpr std::string_view snippet =
                "<Region Type=\"Sector\" Origin=\"(0, 1.5, 0)\" Angle=\"60\" Range=\"20\" HalfHeight=\"1.5\">\n"
                "    <OriginTarget Type=\"Self\"/>\n"
                "</Region>";
            Vector3 leftOfTheActorsFacing(110.0f, 0.2f, 4.0f);
            Vector3 pastTheRightEdge(105.0f, 1.0f, -8.0f);
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;
            // Port: the actor the C# makes inside the assignment is a named local, since the creation data names an
            // actor the game owns.
            Actor self;
            self.SetPosition(Vector3(100.0f, 0.0f, 0.0f));
            self.SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));
            creationData.SetSelf(&self);

            // Port only: the local the C# declares inside the call as out RegionBase? created.
            std::unique_ptr<RegionBase> created;
            bool wasCreated = creationData.GetFactories().GetRegions().TryCreate(creationData, created);
            // Port: created as SectorRegion is a static cast once the type name is checked, since the port has no RTTI.
            SectorRegion* loaded = created != nullptr && created->GetTypeName() == "SectorRegion"
                                       ? static_cast<SectorRegion*>(created.get())
                                       : nullptr;

            CHECK(wasCreated == true);
            CHECK((loaded != nullptr && loaded->GetAngle() == 60.0f));
            CHECK((loaded != nullptr && loaded->GetRange() == 20.0f));
            CHECK((loaded != nullptr && loaded->GetHalfHeight() == 1.5f));
            CHECK((loaded != nullptr && loaded->GetOriginTarget() != nullptr &&
                   loaded->GetOriginTarget()->GetTypeName() == "SelfTarget"));
            CHECK((loaded != nullptr && loaded->IsInRegion(leftOfTheActorsFacing)) == true);
            CHECK((loaded != nullptr && loaded->IsInRegion(pastTheRightEdge) == false));
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(SectorRegionSpec, "RefusesAnAngleOutsideItsLimit")
        {
            for (std::string angle : {"0", "-60", "361"})
            {
                RecordingLogSink logSink;
                // Port: the parsed snippet holds the creation data and the node and factory set it points at.
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(
                    "<Region Type=\"Sector\" Angle=\"" + angle + "\" Range=\"20\" HalfHeight=\"1.5\"/>", logSink);
                AiCreationData& creationData = parsed.CreationData;

                // Port only: the region the C# discards as out _.
                std::unique_ptr<RegionBase> discarded;
                CHECK_MESSAGE(creationData.GetFactories().GetRegions().TryCreate(creationData, discarded) == false,
                              angle);
                CHECK_MESSAGE((logSink.GetEntries() ==
                               StringList{
                                   "Error guard.xml Line 1, the Region element's Angle is not above 0 and at most 360, "
                                   "it reads \"" + angle + "\"",
                                   "Error guard.xml Line 1, the Region element's type Sector failed to initialize",
                               }),
                              angle);
            }

            RecordingLogSink wholeDiscSink;
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsedWholeDisc = LoadingSpecHelpers::ParseForLoad(
                "<Region Type=\"Sector\" Angle=\"360\" Range=\"20\" HalfHeight=\"1.5\"/>", wholeDiscSink);
            AiCreationData& wholeDisc = parsedWholeDisc.CreationData;

            // Port only: the region the C# discards as out _.
            std::unique_ptr<RegionBase> discarded;
            CHECK_MESSAGE(wholeDisc.GetFactories().GetRegions().TryCreate(wholeDisc, discarded) == true,
                          "an Angle of 360 loads");
            CHECK_MESSAGE(wholeDiscSink.GetEntries().empty(), "an Angle of 360 loads");
        }

        TEST_CASE_FIXTURE(SectorRegionSpec, "RefusesARangeAtOrBelowZero")
        {
            for (std::string range : {"0", "-20"})
            {
                RecordingLogSink logSink;
                // Port: the parsed snippet holds the creation data and the node and factory set it points at.
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(
                    "<Region Type=\"Sector\" Angle=\"60\" Range=\"" + range + "\" HalfHeight=\"1.5\"/>", logSink);
                AiCreationData& creationData = parsed.CreationData;

                // Port only: the region the C# discards as out _.
                std::unique_ptr<RegionBase> discarded;
                CHECK_MESSAGE(creationData.GetFactories().GetRegions().TryCreate(creationData, discarded) == false,
                              range);
                CHECK_MESSAGE((logSink.GetEntries() ==
                               StringList{
                                   "Error guard.xml Line 1, the Region element's Range is not above 0, it reads \"" +
                                       range + "\"",
                                   "Error guard.xml Line 1, the Region element's type Sector failed to initialize",
                               }),
                              range);
            }
        }
    }
}
