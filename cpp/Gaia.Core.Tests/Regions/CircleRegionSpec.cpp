#include <cmath>
#include <memory>
#include <numbers>
#include <string_view>
#include <vector>

#include <doctest.h>

#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Regions/CircleRegion.h>
#include <Regions/RegionBase.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Spatial/Rotation.h>
#include <Spatial/Vector3.h>
#include <Targets/PositionTarget.h>
#include <Targets/SelfTarget.h>

#include "Helpers/LoadingSpecHelpers.h"
#include "Helpers/RecordingLogSink.h"
#include "Helpers/SpecSupport.h"
#include "Regions/RegionSpecHelpers.h"

namespace Gaia::Core::Tests::Regions
{
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Regions::CircleRegion;
    using Gaia::Core::Regions::RegionBase;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Targets::PositionTarget;
    using Gaia::Core::Targets::SelfTarget;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;

    /// <summary>Covers <see cref="CircleRegion" />.</summary>
    class CircleRegionSpec
    {
    public:
        CircleRegionSpec()
        {
            BuildRegion();
        }

        void BuildRegion()
        {
            _randomSource = std::make_unique<Xoshiro128RandomSource>(12345);
            _logSink = std::make_unique<RecordingLogSink>();

            _circle = std::make_unique<CircleRegion>();
            _circle->SetOrigin(InitialOrigin);
            _circle->SetRadius(5.0f);
            _circle->SetRandomSource(*_randomSource);
        }

    protected:
        static constexpr Vector3 InitialOrigin = Vector3(10.0f, 0.0f, 10.0f);

        std::unique_ptr<Xoshiro128RandomSource> _randomSource;
        std::unique_ptr<RecordingLogSink> _logSink;

        std::unique_ptr<CircleRegion> _circle;
    };

    TEST_SUITE("CircleRegionSpec")
    {
        TEST_CASE_FIXTURE(CircleRegionSpec, "ContainsWhatIsWithinItsRadius")
        {
            Vector3 origin(10.0f, 0.0f, 10.0f);
            Vector3 insideNearEdge(14.0f, 0.0f, 10.0f);
            Vector3 onEdge(15.0f, 0.0f, 10.0f);
            Vector3 justOutside(16.0f, 0.0f, 10.0f);
            Vector3 boundingSquareCorner(14.0f, 0.0f, 14.0f);

            CHECK(_circle->IsInRegion(origin) == true);
            CHECK(_circle->IsInRegion(insideNearEdge) == true);
            CHECK_MESSAGE(_circle->IsInRegion(onEdge) == true, "the edge counts as inside");
            CHECK(_circle->IsInRegion(justOutside) == false);
            CHECK_MESSAGE(_circle->IsInRegion(boundingSquareCorner) == false, "the bounding square's corner is outside");
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "IgnoresHeight")
        {
            Vector3 farAboveOrigin(10.0f, 100.0f, 10.0f);
            Vector3 farBelowOrigin(10.0f, -100.0f, 10.0f);

            CHECK(_circle->IsInRegion(farAboveOrigin) == true);
            CHECK(_circle->IsInRegion(farBelowOrigin) == true);
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "ContainsItsEdgeFarFromTheWorldsOriginOnceTurned")
        {
            // Twelve points around the disc's edge, one every 30 degrees.
            std::vector<Vector3> onTheBoundary;

            for (int step = 0; step < 12; step++)
            {
                float angle = static_cast<float>(step) * std::numbers::pi_v<float> / 6.0f;

                onTheBoundary.push_back(Vector3(5.0f * std::cos(angle), 0.0f, 5.0f * std::sin(angle)));
            }

            RegionSpecHelpers::AssertItsBoundaryHoldsFarFromTheWorldsOrigin(*_circle, onTheBoundary);
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "HoldsItsEdgeWithinAMillimeter")
        {
            Vector3 alongX(1.0f, 0.0f, 0.0f);
            Vector3 againstZ(0.0f, 0.0f, -1.0f);

            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_circle, alongX * 5.0f, alongX);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_circle, againstZ * 5.0f, againstZ);
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "HoldsAPositionExactlyTheTolerancePastItsEdge")
        {
            // At the world's origin and unturned, a position comes into the disc's plane unchanged, so this one, at the
            // radius and the tolerance added in float, has exactly the squared length the disc compares with, which only an
            // inclusive comparison holds.
            Vector3 exactlyTheTolerancePast(5.0f + 0.001f, 0.0f, 0.0f);

            _circle->SetOrigin(Vector3::Zero);

            CHECK(_circle->IsInRegion(exactlyTheTolerancePast) == true);
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "HoldsItsEdgeWithinAMillimeterInTheWorldAtAnyScale")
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

                // A distance from the axis mixes the plane's two axes, local X and Z, so the tolerance is taken along the one
                // with the smaller scale, Z in each case here, and is 1 mm in the world along it.
                Vector3 alongZ(0.0f, 0.0f, 1.0f);
                Vector3 againstZ(0.0f, 0.0f, -1.0f);

                _circle->SetRotation(RegionSpecHelpers::AwkwardTurn());
                _circle->SetScale(Vector3(scaleX, scaleY, scaleZ));

                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_circle, alongZ * 5.0f, alongZ);
                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_circle, againstZ * 5.0f, againstZ);
            }
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "HoldsItsEdgeWithinAMillimeterAlongXWhenXIsScaledLeast")
        {
            // The plane's smaller scale lies on X here, where HoldsItsEdgeWithinAMillimeterInTheWorldAtAnyScale has it on
            // Z, so the tolerance taken along the plane's axis with the smaller scale is pinned on both, 1 mm in the world
            // along X here.
            Vector3 alongX(1.0f, 0.0f, 0.0f);
            Vector3 againstX(-1.0f, 0.0f, 0.0f);

            _circle->SetRotation(RegionSpecHelpers::AwkwardTurn());
            _circle->SetScale(Vector3(0.5f, 2.0f, 8.0f));

            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_circle, alongX * 5.0f, alongX);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_circle, againstX * 5.0f, againstX);
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "SamplesInsideItself")
        {
            RegionSpecHelpers::AssertEverySampleLandsInside(*_circle);
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "SpreadsSamplesAllAroundItsOrigin")
        {
            // A sampler that turned through a quarter of a circle or less would still land every sample inside, all in one
            // quarter, so the test asks for a sample in each quarter around Origin. Fifty uniform samples leave some
            // quarter empty with a chance of about one in four hundred thousand, and the seeded source draws the same
            // fifty every run.
            bool sawLowerLeft = false;
            bool sawLowerRight = false;
            bool sawUpperLeft = false;
            bool sawUpperRight = false;

            for (int sampleIndex = 0; sampleIndex < RegionSpecHelpers::SampleCount; sampleIndex++)
            {
                // Port only: the local the C# declares inside the call as out Vector3 position.
                Vector3 position;
                _circle->TryGetRandomPosition(position);

                sawLowerLeft |= position.GetX() < InitialOrigin.GetX() && position.GetZ() < InitialOrigin.GetZ();
                sawLowerRight |= position.GetX() > InitialOrigin.GetX() && position.GetZ() < InitialOrigin.GetZ();
                sawUpperLeft |= position.GetX() < InitialOrigin.GetX() && position.GetZ() > InitialOrigin.GetZ();
                sawUpperRight |= position.GetX() > InitialOrigin.GetX() && position.GetZ() > InitialOrigin.GetZ();
            }

            CHECK_MESSAGE(sawLowerLeft == true, "a sample in the lower left quarter");
            CHECK_MESSAGE(sawLowerRight == true, "a sample in the lower right quarter");
            CHECK_MESSAGE(sawUpperLeft == true, "a sample in the upper left quarter");
            CHECK_MESSAGE(sawUpperRight == true, "a sample in the upper right quarter");
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "SpreadsItsSamplesEvenlyOverItsArea")
        {
            // A quarter of the disc's area lies within half its Radius of Origin, and half of it past Origin along Z. A
            // pick without the square root puts half its samples within half the Radius, and a turn through half a circle
            // puts every sample past Origin along Z. Each window is about five spreads of 2,000 samples either side of the
            // fraction expected, so a uniform pick falls outside one with a chance under one in a million. The seeded
            // source draws the same 2,000 every run. The cylinder takes the same pick, MathHelpers.RandomInDisc.
            const int sampleCount = 2000;
            int withinHalfTheRadius = 0;
            int pastOriginAlongZ = 0;

            for (int sampleIndex = 0; sampleIndex < sampleCount; sampleIndex++)
            {
                // Port only: the local the C# declares inside the call as out Vector3 position.
                Vector3 position;
                _circle->TryGetRandomPosition(position);

                float alongX = position.GetX() - InitialOrigin.GetX();
                float alongZ = position.GetZ() - InitialOrigin.GetZ();

                withinHalfTheRadius += alongX * alongX + alongZ * alongZ <= 6.25f ? 1 : 0;
                pastOriginAlongZ += alongZ > 0.0f ? 1 : 0;
            }

            // Port: each share is taken into a local, since Is.InRange compares the one value with both bounds.
            float withinHalfTheRadiusShare = static_cast<float>(withinHalfTheRadius) / static_cast<float>(sampleCount);
            float pastOriginAlongZShare = static_cast<float>(pastOriginAlongZ) / static_cast<float>(sampleCount);
            CHECK_MESSAGE((withinHalfTheRadiusShare >= 0.2f && withinHalfTheRadiusShare <= 0.3f),
                          "within half the Radius of Origin");
            CHECK_MESSAGE((pastOriginAlongZShare >= 0.44f && pastOriginAlongZShare <= 0.56f), "past Origin along Z");
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "ReportsASampleAtItsOriginsHeight")
        {
            _circle->SetOrigin(Vector3(10.0f, 7.0f, 10.0f));

            // Port only: the local the C# declares inside the call as out Vector3 position.
            Vector3 position;
            _circle->TryGetRandomPosition(position);

            CHECK(position.GetY() == 7.0f);
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "StandsOnEdgeWithItsRotation")
        {
            // Pitched a quarter turn, the disc stands upright across the world's Z, so it ignores Z instead of height.
            Vector3 farAlongZ(10.0f, 4.0f, 20.0f);
            Vector3 farAboveOrigin(10.0f, 100.0f, 10.0f);

            _circle->SetRotation(Rotation::FromEulerAngles(90.0f, 0.0f, 0.0f));

            CHECK(_circle->IsInRegion(farAlongZ) == true);
            CHECK_MESSAGE(_circle->IsInRegion(farAboveOrigin) == false, "height is no longer ignored");
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "SamplesInsideItselfOnEdge")
        {
            _circle->SetRotation(Rotation::FromEulerAngles(90.0f, 0.0f, 0.0f));

            RegionSpecHelpers::AssertEverySampleLandsInside(*_circle);
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "CarriesItsOriginAsAnOffsetFromItsTarget")
        {
            // The fixture's Origin of (10, 0, 10) is an offset from the target, so the disc's middle is at (110, 0, 110).
            // The target's own position is 14 from that middle, outside the disc of radius 5.
            Vector3 nearTheOffsetMiddle(112.0f, 0.0f, 110.0f);
            Vector3 besideTheTarget(102.0f, 0.0f, 100.0f);
            Vector3 nearTheSecondOffsetMiddle(212.0f, 0.0f, 210.0f);

            // Port: the disc owns the target, and the test keeps a pointer to move it.
            auto ownedTarget = std::make_unique<PositionTarget>();
            ownedTarget->SetPosition(Vector3(100.0f, 0.0f, 100.0f));
            PositionTarget* target = ownedTarget.get();
            _circle->SetOriginTarget(std::move(ownedTarget));

            CHECK_MESSAGE(_circle->IsInRegion(InitialOrigin) == false, "Origin alone no longer places the disc");
            CHECK(_circle->IsInRegion(nearTheOffsetMiddle) == true);
            CHECK_MESSAGE(_circle->IsInRegion(besideTheTarget) == false, "the target's position does not replace Origin");

            target->SetPosition(Vector3(200.0f, 0.0f, 200.0f));

            CHECK(_circle->IsInRegion(nearTheSecondOffsetMiddle) == true);
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "ContainsNothingWhenItsOriginTargetHasNoPosition")
        {
            auto target = std::make_unique<SelfTarget>();
            _circle->SetOriginTarget(std::move(target));

            // Port only: the local the C# discards as out _.
            Vector3 position;
            CHECK(_circle->IsInRegion(InitialOrigin) == false);
            CHECK(_circle->TryGetRandomPosition(position) == false);
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "LoadsItsGeometryAndOriginTarget")
        {
            constexpr std::string_view snippet =
                "<Region Type=\"Circle\" Radius=\"5\">\n"
                "    <OriginTarget Type=\"Position\" Position=\"(100, 0, 100)\"/>\n"
                "</Region>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            CircleRegion loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetRadius() == 5.0f);
            CHECK((loaded.GetOriginTarget() != nullptr &&
                   loaded.GetOriginTarget()->GetTypeName() == "PositionTarget"));
            CHECK_MESSAGE(loaded.IsInRegion(Vector3(102.0f, 0.0f, 102.0f)) == true,
                          "containment follows the loaded origin target, and no Origin need be written");
            CHECK(loaded.IsInRegion(Vector3(2.0f, 0.0f, 2.0f)) == false);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "LoadsItsAbsoluteRotation")
        {
            // The design's circle under a drone that banks and pitches as it flies, moving with it and never tilting
            // with it.
            constexpr std::string_view snippet =
                "<Region Type=\"Circle\" Radius=\"3\" AbsoluteRotation=\"true\">\n"
                "    <OriginTarget Type=\"Self\"/>\n"
                "</Region>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            // Port only: the local the C# declares inside the call as out RegionBase? loaded.
            std::unique_ptr<RegionBase> loaded;
            bool wasCreated = creationData.GetFactories().GetRegions().TryCreate(creationData, loaded);

            CHECK(wasCreated == true);
            CHECK((loaded != nullptr && loaded->GetAbsoluteRotation()) == true);
            CHECK((loaded != nullptr && loaded->GetAbsoluteScale() == false));
            CHECK((loaded != nullptr && loaded->GetOriginTarget() != nullptr &&
                   loaded->GetOriginTarget()->GetTypeName() == "SelfTarget"));
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "RefusesANodeMissingItsRadius")
        {
            constexpr std::string_view snippet = "<Region Type=\"Circle\" Origin=\"(0, 0, 0)\"/>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            CircleRegion loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Region element has no Radius attribute",
                  });
        }

        TEST_CASE_FIXTURE(CircleRegionSpec, "RefusesASecondOriginTarget")
        {
            constexpr std::string_view snippet =
                "<Region Type=\"Circle\" Radius=\"5\">\n"
                "    <OriginTarget Type=\"Position\" Position=\"(100, 0, 100)\"/>\n"
                "    <OriginTarget Type=\"Position\" Position=\"(200, 0, 200)\"/>\n"
                "</Region>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            // The factory refuses the second child before Init runs, so the test loads through the factory rather than
            // calling Init.
            // Port only: the local the C# declares inside the call as out RegionBase? loaded.
            std::unique_ptr<RegionBase> loaded;
            bool wasCreated = creationData.GetFactories().GetRegions().TryCreate(creationData, loaded);

            CHECK(wasCreated == false);
            CHECK(loaded == nullptr);
            CHECK_MESSAGE((_logSink->GetEntries() ==
                           StringList{
                               "Error guard.xml Line 3, the Region element takes only one OriginTarget element",
                           }),
                          "silently keeping one of two targets would ship half of what was written");
        }
    }
}
