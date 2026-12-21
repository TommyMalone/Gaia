#include <memory>
#include <string_view>
#include <vector>

#include <doctest.h>

#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Regions/BoxRegion.h>
#include <Regions/RegionBase.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Spatial/Rotation.h>
#include <Spatial/Vector3.h>

#include "Helpers/LoadingSpecHelpers.h"
#include "Helpers/RecordingLogSink.h"
#include "Helpers/SpecSupport.h"
#include "Regions/RegionSpecHelpers.h"

namespace Gaia::Core::Tests::Regions
{
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Regions::BoxRegion;
    using Gaia::Core::Regions::RegionBase;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Vector3;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;

    /// <summary>Covers <see cref="BoxRegion" />.</summary>
    class BoxRegionSpec
    {
    public:
        BoxRegionSpec()
        {
            BuildRegion();
        }

        void BuildRegion()
        {
            _randomSource = std::make_unique<Xoshiro128RandomSource>(12345);
            _logSink = std::make_unique<RecordingLogSink>();

            _box = std::make_unique<BoxRegion>();
            _box->SetOrigin(Vector3(5.0f, 1.5f, 10.0f));
            _box->SetExtents(Vector3(5.0f, 1.5f, 10.0f));
            _box->SetRandomSource(*_randomSource);
        }

    protected:
        std::unique_ptr<Xoshiro128RandomSource> _randomSource;
        std::unique_ptr<RecordingLogSink> _logSink;

        std::unique_ptr<BoxRegion> _box;
    };

    TEST_SUITE("BoxRegionSpec")
    {
        TEST_CASE_FIXTURE(BoxRegionSpec, "ContainsWhatIsWithinItsExtents")
        {
            Vector3 middle(5.0f, 1.0f, 10.0f);
            Vector3 onCeiling(5.0f, 3.0f, 10.0f);
            Vector3 aboveCeiling(5.0f, 4.0f, 10.0f);
            Vector3 belowFloor(5.0f, -1.0f, 10.0f);

            CHECK(_box->IsInRegion(middle) == true);
            CHECK_MESSAGE(_box->IsInRegion(onCeiling) == true, "the ceiling counts as inside");
            CHECK(_box->IsInRegion(aboveCeiling) == false);
            CHECK(_box->IsInRegion(belowFloor) == false);
        }

        TEST_CASE_FIXTURE(BoxRegionSpec, "ContainsItsFacesFarFromTheWorldsOriginOnceTurned")
        {
            // The box's eight corners, the middle of each of its six faces, and three points elsewhere on its faces.
            std::vector<Vector3> onTheBoundary = {
                Vector3(-5.0f, -1.5f, -10.0f), Vector3(5.0f, -1.5f, -10.0f), Vector3(-5.0f, 1.5f, -10.0f),
                Vector3(5.0f, 1.5f, -10.0f), Vector3(-5.0f, -1.5f, 10.0f), Vector3(5.0f, -1.5f, 10.0f),
                Vector3(-5.0f, 1.5f, 10.0f), Vector3(5.0f, 1.5f, 10.0f), Vector3(-5.0f, 0.0f, 0.0f),
                Vector3(5.0f, 0.0f, 0.0f), Vector3(0.0f, -1.5f, 0.0f), Vector3(0.0f, 1.5f, 0.0f),
                Vector3(0.0f, 0.0f, -10.0f), Vector3(0.0f, 0.0f, 10.0f), Vector3(5.0f, 0.7f, -3.3f),
                Vector3(-2.2f, 1.5f, 6.1f), Vector3(1.9f, -0.4f, -10.0f),
            };

            RegionSpecHelpers::AssertItsBoundaryHoldsFarFromTheWorldsOrigin(*_box, onTheBoundary);
        }

        TEST_CASE_FIXTURE(BoxRegionSpec, "HoldsItsFacesWithinAMillimeter")
        {
            std::vector<Vector3> outwardFromEachFace = {
                Vector3(1.0f, 0.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f),
                Vector3(0.0f, -1.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(0.0f, 0.0f, -1.0f),
            };

            for (Vector3 outward : outwardFromEachFace)
            {
                Vector3 middleOfTheFace(outward.GetX() * 5.0f, outward.GetY() * 1.5f, outward.GetZ() * 10.0f);

                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_box, middleOfTheFace, outward);
            }
        }

        TEST_CASE_FIXTURE(BoxRegionSpec, "HoldsItsFacesWithinAMillimeterInTheWorldAtAnyScale")
        {
            // Port: the four [TestCase] rows, each run in turn as scaleX, scaleY and scaleZ. Each row starts with
            // BuildRegion, as NUnit runs SetUp before each row.
            struct Row
            {
                float scaleX;
                float scaleY;
                float scaleZ;
            };
            const Row rows[] = {
                {100.0f, 100.0f, 100.0f}, {0.01f, 0.01f, 0.01f}, {8.0f, 0.5f, 2.0f}, {-2.0f, 0.5f, 8.0f}};

            for (const Row& row : rows)
            {
                float scaleX = row.scaleX;
                float scaleY = row.scaleY;
                float scaleZ = row.scaleZ;
                CAPTURE(scaleX);
                CAPTURE(scaleY);
                CAPTURE(scaleZ);

                BuildRegion();

                // A negative scale mirrors the box, and the tolerance along that axis is divided by the scale's size.
                std::vector<Vector3> outwardFromEachFace = {
                    Vector3(1.0f, 0.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f),
                    Vector3(0.0f, -1.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(0.0f, 0.0f, -1.0f),
                };

                _box->SetRotation(RegionSpecHelpers::AwkwardTurn());
                _box->SetScale(Vector3(scaleX, scaleY, scaleZ));

                for (Vector3 outward : outwardFromEachFace)
                {
                    Vector3 middleOfTheFace(outward.GetX() * 5.0f, outward.GetY() * 1.5f, outward.GetZ() * 10.0f);

                    RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_box, middleOfTheFace, outward);
                }
            }
        }

        TEST_CASE_FIXTURE(BoxRegionSpec, "HoldsAPositionExactlyTheTolerancePastAFace")
        {
            // Port: the three [TestCase] rows, each run in turn as x, y and z. Each row starts with BuildRegion, as
            // NUnit runs SetUp before each row.
            struct Row
            {
                float x;
                float y;
                float z;
            };
            const Row rows[] = {{5.0f + 0.001f, 0.0f, 0.0f}, {0.0f, 1.5f + 0.001f, 0.0f}, {0.0f, 0.0f, 10.0f + 0.001f}};

            for (const Row& row : rows)
            {
                float x = row.x;
                float y = row.y;
                float z = row.z;
                CAPTURE(x);
                CAPTURE(y);
                CAPTURE(z);

                BuildRegion();

                // At the world's origin and unturned, a position comes into the box's own coordinates unchanged, so this one's
                // coordinate on its axis is exactly the sum the box compares with, its extent and the tolerance added in float,
                // which only an inclusive comparison holds.
                Vector3 exactlyTheTolerancePast(x, y, z);

                _box->SetOrigin(Vector3::Zero);

                CHECK(_box->IsInRegion(exactlyTheTolerancePast) == true);
            }
        }

        TEST_CASE_FIXTURE(BoxRegionSpec, "SamplesInsideItself")
        {
            RegionSpecHelpers::AssertEverySampleLandsInside(*_box);
        }

        TEST_CASE_FIXTURE(BoxRegionSpec, "SamplesBelowItsOriginAlongEveryAxis")
        {
            // A sampler that guessed from zero to Extents would still land every sample inside the box, in the eighth of it
            // past Origin, so the test asks for a sample below Origin on each axis. The chance that fifty uniform samples
            // all lie past Origin on one axis is one in 2 to the 50th.
            bool sawBelowOriginAlongX = false;
            bool sawBelowOriginAlongY = false;
            bool sawBelowOriginAlongZ = false;

            for (int sampleIndex = 0; sampleIndex < RegionSpecHelpers::SampleCount; sampleIndex++)
            {
                // Port only: the local the C# declares inside the call as out Vector3 position.
                Vector3 position;
                _box->TryGetRandomPosition(position);

                sawBelowOriginAlongX |= position.GetX() < 5.0f;
                sawBelowOriginAlongY |= position.GetY() < 1.5f;
                sawBelowOriginAlongZ |= position.GetZ() < 10.0f;
            }

            CHECK(sawBelowOriginAlongX == true);
            CHECK(sawBelowOriginAlongY == true);
            CHECK(sawBelowOriginAlongZ == true);
        }

        TEST_CASE_FIXTURE(BoxRegionSpec, "SpreadsItsSamplesEvenlyThroughItsVolume")
        {
            // A Scale of (2, 1, 0.5) stretches the box to run from -5 to 15 along X, 0 to 3 along Y and 5 to 15 along Z.
            // Along each axis, a quarter of its volume lies in the quarter of its length nearest its lowest face. A roll
            // squared puts half the samples in each of those quarters, and a Z drawn between the bounds of Y puts none in
            // the one along Z. The box is scaled so that a sample placed by Origin and Rotation alone, the Scale left out,
            // fails too, since it puts none in the one along X. Each window is about five spreads of 2,000 samples either
            // side of the quarter expected, so a uniform pick falls outside one with a chance under one in a million. The
            // seeded source draws the same 2,000 every run. The rectangle takes the same pick along each of its axes,
            // MathHelpers.RandomInRange.
            const int sampleCount = 2000;
            int nearestTheLowestX = 0;
            int nearestTheLowestY = 0;
            int nearestTheLowestZ = 0;

            _box->SetScale(Vector3(2.0f, 1.0f, 0.5f));

            for (int sampleIndex = 0; sampleIndex < sampleCount; sampleIndex++)
            {
                // Port only: the local the C# declares inside the call as out Vector3 position.
                Vector3 position;
                _box->TryGetRandomPosition(position);

                nearestTheLowestX += position.GetX() < 0.0f ? 1 : 0;
                nearestTheLowestY += position.GetY() < 0.75f ? 1 : 0;
                nearestTheLowestZ += position.GetZ() < 7.5f ? 1 : 0;
            }

            // Port: each share is taken into a local, since Is.InRange compares the one value with both bounds.
            float nearestTheLowestXShare = static_cast<float>(nearestTheLowestX) / static_cast<float>(sampleCount);
            float nearestTheLowestYShare = static_cast<float>(nearestTheLowestY) / static_cast<float>(sampleCount);
            float nearestTheLowestZShare = static_cast<float>(nearestTheLowestZ) / static_cast<float>(sampleCount);
            CHECK_MESSAGE((nearestTheLowestXShare >= 0.2f && nearestTheLowestXShare <= 0.3f), "below 0 along X");
            CHECK_MESSAGE((nearestTheLowestYShare >= 0.2f && nearestTheLowestYShare <= 0.3f), "below 0.75 along Y");
            CHECK_MESSAGE((nearestTheLowestZShare >= 0.2f && nearestTheLowestZShare <= 0.3f), "below 7.5 along Z");
        }

        TEST_CASE_FIXTURE(BoxRegionSpec, "ReachesItsExtentsOutFromItsCenter")
        {
            Vector3 center(5.0f, 1.0f, 10.0f);
            Vector3 extents(5.0f, 2.0f, 10.0f);

            BoxRegion box(center, extents);

            CHECK(box.GetOrigin() == center);
            CHECK(box.GetExtents() == extents);
            CHECK(box.IsInRegion(center) == true);
        }

        TEST_CASE_FIXTURE(BoxRegionSpec, "SamplesInsideItselfOnceTurned")
        {
            _box->SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));

            RegionSpecHelpers::AssertEverySampleLandsInside(*_box);
        }

        TEST_CASE_FIXTURE(BoxRegionSpec, "LoadsItsOriginRotationAndExtents")
        {
            // A box 4 along its right, 2 along its up and 1 along its forward, centered at (12, 1, 4) and turned 30
            // degrees right. The position is 1.84 along its right and 0.02 along its forward from its middle, so the
            // box holds it only once Origin, Rotation and Extents are all read. The snippet loads through the factory,
            // which refuses an attribute the description does not name, so the description is held as well as the
            // reads.
            constexpr std::string_view snippet =
                "<Region Type=\"Box\" Origin=\"(12, 1, 4)\" Rotation=\"(0, 30, 0)\" Extents=\"(2, 1, 0.5)\"/>";
            Vector3 alongTheTurnedRight(13.6f, 1.0f, 3.1f);
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            // Port only: the local the C# declares inside the call as out RegionBase? loaded.
            std::unique_ptr<RegionBase> loaded;
            bool wasCreated = creationData.GetFactories().GetRegions().TryCreate(creationData, loaded);

            CHECK(wasCreated == true);
            CHECK((loaded != nullptr && loaded->IsInRegion(alongTheTurnedRight)) == true);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(BoxRegionSpec, "RefusesTheCornersItNoLongerTakes")
        {
            constexpr std::string_view snippet = "<Region Type=\"Box\" Extents=\"(5, 5, 5)\" Min=\"(0, 0, 0)\"/>";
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

        TEST_CASE_FIXTURE(BoxRegionSpec, "RefusesAZeroScale")
        {
            constexpr std::string_view snippet = "<Region Type=\"Box\" Scale=\"(0, 1, 1)\" Extents=\"(1, 1, 1)\"/>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            BoxRegion loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Region element's Scale attribute has a zero component, which leaves "
                      "the shape containing nothing",
                  });
        }

        TEST_CASE_FIXTURE(BoxRegionSpec, "ReadsANegativeExtentAsItsSize")
        {
            Vector3 withinTheFlippedExtent(0.9f, 0.0f, 0.0f);
            Vector3 flippedExtents(1.0f, 1.0f, 1.0f);

            BoxRegion box;
            box.SetExtents(Vector3(-1.0f, 1.0f, 1.0f));

            CHECK_MESSAGE(box.IsInRegion(withinTheFlippedExtent) == true, "an extent of -1 stored as given holds nothing");
            CHECK(box.GetExtents() == flippedExtents);
        }
    }
}
