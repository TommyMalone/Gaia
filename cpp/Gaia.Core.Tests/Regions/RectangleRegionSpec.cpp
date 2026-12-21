#include <memory>
#include <string_view>
#include <vector>

#include <doctest.h>

#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Regions/RectangleRegion.h>
#include <Regions/RegionBase.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Spatial/Rotation.h>
#include <Spatial/Vector2.h>
#include <Spatial/Vector3.h>
#include <Targets/PositionTarget.h>

#include "Helpers/LoadingSpecHelpers.h"
#include "Helpers/RecordingLogSink.h"
#include "Helpers/SpecSupport.h"
#include "Regions/RegionSpecHelpers.h"

namespace Gaia::Core::Tests::Regions
{
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Regions::RectangleRegion;
    using Gaia::Core::Regions::RegionBase;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Vector2;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Targets::PositionTarget;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;

    /// <summary>Covers <see cref="RectangleRegion" />, and the Origin and Rotation loading every shape shares.</summary>
    class RectangleRegionSpec
    {
    public:
        RectangleRegionSpec()
        {
            BuildRegion();
        }

        void BuildRegion()
        {
            _randomSource = std::make_unique<Xoshiro128RandomSource>(12345);
            _logSink = std::make_unique<RecordingLogSink>();

            _rectangle = std::make_unique<RectangleRegion>();
            _rectangle->SetExtents(Vector2(5.0f, 10.0f));
            _rectangle->SetRandomSource(*_randomSource);
        }

    protected:
        std::unique_ptr<Xoshiro128RandomSource> _randomSource;
        std::unique_ptr<RecordingLogSink> _logSink;

        std::unique_ptr<RectangleRegion> _rectangle;
    };

    TEST_SUITE("RectangleRegionSpec")
    {
        TEST_CASE_FIXTURE(RectangleRegionSpec, "ContainsWhatIsWithinItsExtents")
        {
            Vector3 middle(0.0f, 0.0f, 0.0f);
            Vector3 nearCorner(-5.0f, 0.0f, -10.0f);
            Vector3 farCorner(5.0f, 0.0f, 10.0f);
            Vector3 pastTheLeftSide(-6.0f, 0.0f, 0.0f);
            Vector3 pastTheNearSide(0.0f, 0.0f, -11.0f);
            Vector3 pastTheFarSide(0.0f, 0.0f, 11.0f);

            CHECK(_rectangle->IsInRegion(middle) == true);
            CHECK_MESSAGE(_rectangle->IsInRegion(nearCorner) == true, "the corner counts as inside");
            CHECK_MESSAGE(_rectangle->IsInRegion(farCorner) == true, "the far corner counts as inside");
            CHECK(_rectangle->IsInRegion(pastTheLeftSide) == false);
            CHECK(_rectangle->IsInRegion(pastTheNearSide) == false);
            CHECK(_rectangle->IsInRegion(pastTheFarSide) == false);
        }

        TEST_CASE_FIXTURE(RectangleRegionSpec, "IgnoresHeight")
        {
            Vector3 farAboveMiddle(0.0f, 100.0f, 0.0f);

            CHECK(_rectangle->IsInRegion(farAboveMiddle) == true);
        }

        TEST_CASE_FIXTURE(RectangleRegionSpec, "ContainsItsEdgesFarFromTheWorldsOriginOnceTurned")
        {
            // The rectangle's four corners, the middle of each of its four edges, and four points elsewhere on its edges.
            std::vector<Vector3> onTheBoundary = {
                Vector3(-5.0f, 0.0f, -10.0f), Vector3(5.0f, 0.0f, -10.0f), Vector3(-5.0f, 0.0f, 10.0f),
                Vector3(5.0f, 0.0f, 10.0f),   Vector3(-5.0f, 0.0f, 0.0f),  Vector3(5.0f, 0.0f, 0.0f),
                Vector3(0.0f, 0.0f, -10.0f),  Vector3(0.0f, 0.0f, 10.0f),  Vector3(5.0f, 0.0f, 3.3f),
                Vector3(-5.0f, 0.0f, -7.1f),  Vector3(-1.7f, 0.0f, -10.0f), Vector3(2.9f, 0.0f, 10.0f),
            };

            RegionSpecHelpers::AssertItsBoundaryHoldsFarFromTheWorldsOrigin(*_rectangle, onTheBoundary);
        }

        TEST_CASE_FIXTURE(RectangleRegionSpec, "HoldsItsEdgesWithinAMillimeter")
        {
            std::vector<Vector3> outwardFromEachEdge = {
                Vector3(1.0f, 0.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(0.0f, 0.0f, -1.0f),
            };

            for (Vector3 outward : outwardFromEachEdge)
            {
                Vector3 middleOfTheEdge(outward.GetX() * 5.0f, 0.0f, outward.GetZ() * 10.0f);

                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_rectangle, middleOfTheEdge, outward);
            }
        }

        TEST_CASE_FIXTURE(RectangleRegionSpec, "HoldsAPositionExactlyTheTolerancePastAnEdge")
        {
            // Port: the two [TestCase] rows, each run in turn as x and z. Each row starts with BuildRegion, as NUnit
            // runs SetUp before each row.
            struct Row
            {
                float x;
                float z;
            };
            const Row rows[] = {{5.0f + 0.001f, 0.0f}, {0.0f, 10.0f + 0.001f}};

            for (const Row& row : rows)
            {
                float x = row.x;
                float z = row.z;
                CAPTURE(x);
                CAPTURE(z);

                BuildRegion();

                // At the world's origin and unturned, a position comes into the rectangle's plane unchanged, so this one's
                // coordinate on its axis is exactly the sum the rectangle compares with, its extent and the tolerance added in
                // float, which only an inclusive comparison holds.
                Vector3 exactlyTheTolerancePast(x, 0.0f, z);

                CHECK(_rectangle->IsInRegion(exactlyTheTolerancePast) == true);
            }
        }

        TEST_CASE_FIXTURE(RectangleRegionSpec, "HoldsItsEdgesWithinAMillimeterInTheWorldAtAnyScale")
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

                std::vector<Vector3> outwardFromEachEdge = {
                    Vector3(1.0f, 0.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f),
                    Vector3(0.0f, 0.0f, -1.0f),
                };

                _rectangle->SetRotation(RegionSpecHelpers::AwkwardTurn());
                _rectangle->SetScale(Vector3(scaleX, scaleY, scaleZ));

                for (Vector3 outward : outwardFromEachEdge)
                {
                    Vector3 middleOfTheEdge(outward.GetX() * 5.0f, 0.0f, outward.GetZ() * 10.0f);

                    RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_rectangle, middleOfTheEdge,
                                                                                          outward);
                }
            }
        }

        TEST_CASE_FIXTURE(RectangleRegionSpec, "SamplesInsideItself")
        {
            RegionSpecHelpers::AssertEverySampleLandsInside(*_rectangle);
        }

        TEST_CASE_FIXTURE(RectangleRegionSpec, "SamplesBelowItsOriginAlongBothAxes")
        {
            // A sampler that guessed from zero to Extents would still land every sample inside the rectangle, in the
            // quarter of it past Origin, so the test asks for a sample below Origin on each axis. The chance that fifty
            // uniform samples all lie past Origin on one axis is one in 2 to the 50th.
            bool sawBelowOriginAlongX = false;
            bool sawBelowOriginAlongZ = false;

            for (int sampleIndex = 0; sampleIndex < RegionSpecHelpers::SampleCount; sampleIndex++)
            {
                // Port only: the local the C# declares inside the call as out Vector3 position.
                Vector3 position;
                _rectangle->TryGetRandomPosition(position);

                sawBelowOriginAlongX |= position.GetX() < 0.0f;
                sawBelowOriginAlongZ |= position.GetZ() < 0.0f;
            }

            CHECK(sawBelowOriginAlongX == true);
            CHECK(sawBelowOriginAlongZ == true);
        }

        TEST_CASE_FIXTURE(RectangleRegionSpec, "ReachesItsExtentsOutFromItsCenter")
        {
            Vector3 center(100.0f, 0.0f, 50.0f);
            Vector2 extents(5.0f, 10.0f);

            RectangleRegion rectangle(center, extents);

            CHECK(rectangle.GetOrigin() == center);
            CHECK(rectangle.GetExtents() == extents);
            CHECK(rectangle.IsInRegion(center) == true);
        }

        TEST_CASE_FIXTURE(RectangleRegionSpec, "MeasuresItsExtentsFromItsOrigin")
        {
            Vector3 rightOfAndBehindTheMovedMiddle(104.0f, 0.0f, 91.0f);
            Vector3 middleOfTheWorld(0.0f, 0.0f, 0.0f);

            _rectangle->SetOrigin(Vector3(100.0f, 7.0f, 100.0f));
            // Port only: the local the C# declares inside the call as out Vector3 sample.
            Vector3 sample;
            _rectangle->TryGetRandomPosition(sample);

            CHECK(_rectangle->IsInRegion(rightOfAndBehindTheMovedMiddle) == true);
            CHECK(_rectangle->IsInRegion(middleOfTheWorld) == false);
            CHECK_MESSAGE(sample.GetY() == 7.0f, "a sample lies in the rectangle's plane, through Origin");
        }

        TEST_CASE_FIXTURE(RectangleRegionSpec, "TurnsAboutItsOriginWithItsRotation")
        {
            // A quarter turn to the right swings the long side from the world's Z onto its X, so the rectangle now runs
            // from X of -10 to 10 and Z of -5 to 5.
            Vector3 insideOnceTurned(8.0f, 0.0f, 0.0f);
            Vector3 insideBeforeTurning(0.0f, 0.0f, 8.0f);

            _rectangle->SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));

            CHECK(_rectangle->IsInRegion(insideOnceTurned) == true);
            CHECK(_rectangle->IsInRegion(insideBeforeTurning) == false);
        }

        TEST_CASE_FIXTURE(RectangleRegionSpec, "SamplesInsideItselfOnceTurned")
        {
            _rectangle->SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));

            RegionSpecHelpers::AssertEverySampleLandsInside(*_rectangle);
        }

        TEST_CASE_FIXTURE(RectangleRegionSpec, "LoadsItsOriginRotationAndExtents")
        {
            constexpr std::string_view snippet =
                "<Region Type=\"Rectangle\" Origin=\"(100, 0, 100)\" Rotation=\"(0, 90, 0)\" Extents=\"(5, 10)\"/>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            RectangleRegion loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetOrigin() == Vector3(100.0f, 0.0f, 100.0f));
            CHECK(loaded.GetExtents() == Vector2(5.0f, 10.0f));
            CHECK_MESSAGE(loaded.IsInRegion(Vector3(108.0f, 0.0f, 100.0f)) == true,
                          "turned a quarter turn about Origin");
            CHECK_MESSAGE(loaded.IsInRegion(Vector3(100.0f, 0.0f, 108.0f)) == false, "where it would lie unturned");
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(RectangleRegionSpec, "LiesOnTheGroundAtTheWorldsOriginByDefault")
        {
            constexpr std::string_view snippet = "<Region Type=\"Rectangle\" Extents=\"(5, 10)\"/>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            RectangleRegion loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetOrigin() == Vector3::Zero);
            CHECK(loaded.GetRotation() == Rotation::Identity);
            CHECK(loaded.IsInRegion(Vector3(4.0f, 0.0f, -9.0f)) == true);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(RectangleRegionSpec, "RefusesTheCornersItNoLongerTakes")
        {
            constexpr std::string_view snippet = "<Region Type=\"Rectangle\" Extents=\"(5, 10)\" Min=\"(0, 0)\"/>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            // The factory refuses the attribute before Init runs, so the test loads through the factory rather than
            // calling Init.
            // Port only: the local the C# declares inside the call as out RegionBase? loaded.
            std::unique_ptr<RegionBase> loaded;
            bool wasCreated = creationData.GetFactories().GetRegions().TryCreate(creationData, loaded);

            CHECK(wasCreated == false);
            CHECK(loaded == nullptr);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Region element does not take the Min attribute",
                  });
        }

        TEST_CASE_FIXTURE(RectangleRegionSpec, "FollowsItsOriginTarget")
        {
            Vector3 rightOfAndBehindTheFirstPosition(104.0f, 0.0f, 91.0f);
            Vector3 rightOfAndBehindTheSecondPosition(204.0f, 0.0f, 191.0f);
            Vector3 middleOfTheWorld(0.0f, 0.0f, 0.0f);

            // Port: the rectangle owns the target, and the test keeps a pointer to move it.
            auto ownedTarget = std::make_unique<PositionTarget>();
            ownedTarget->SetPosition(Vector3(100.0f, 0.0f, 100.0f));
            PositionTarget* target = ownedTarget.get();
            _rectangle->SetOriginTarget(std::move(ownedTarget));

            CHECK(_rectangle->IsInRegion(rightOfAndBehindTheFirstPosition) == true);
            CHECK_MESSAGE(_rectangle->IsInRegion(middleOfTheWorld) == false, "where it lies without the target");

            target->SetPosition(Vector3(200.0f, 0.0f, 200.0f));

            CHECK(_rectangle->IsInRegion(rightOfAndBehindTheSecondPosition) == true);
        }

        TEST_CASE_FIXTURE(RectangleRegionSpec, "ReadsANegativeExtentAsItsSize")
        {
            Vector3 withinTheFlippedExtent(0.9f, 0.0f, 0.0f);
            Vector2 flippedExtents(1.0f, 2.0f);

            RectangleRegion rectangle;
            rectangle.SetExtents(Vector2(-1.0f, -2.0f));

            CHECK_MESSAGE(rectangle.IsInRegion(withinTheFlippedExtent) == true,
                          "an extent of -1 or -2 stored as given holds nothing");
            CHECK(rectangle.GetExtents() == flippedExtents);
        }
    }
}
