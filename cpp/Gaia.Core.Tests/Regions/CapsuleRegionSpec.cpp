#include <cmath>
#include <memory>
#include <numbers>
#include <vector>

#include <doctest.h>

#include <Regions/CapsuleRegion.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Spatial/Rotation.h>
#include <Spatial/Vector3.h>
#include <Targets/PositionTarget.h>

#include "Regions/RegionSpecHelpers.h"

namespace Gaia::Core::Tests::Regions
{
    using Gaia::Core::Regions::CapsuleRegion;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Targets::PositionTarget;

    /// <summary>Covers <see cref="CapsuleRegion" />.</summary>
    class CapsuleRegionSpec
    {
    public:
        CapsuleRegionSpec()
        {
            BuildRegion();
        }

        void BuildRegion()
        {
            _randomSource = std::make_unique<Xoshiro128RandomSource>(12345);

            _capsule = std::make_unique<CapsuleRegion>();
            _capsule->SetOrigin(Vector3(10.0f, 5.0f, 10.0f));
            _capsule->SetHalfHeight(5.0f);
            _capsule->SetRadius(2.0f);
            _capsule->SetRandomSource(*_randomSource);
        }

    protected:
        std::unique_ptr<Xoshiro128RandomSource> _randomSource;

        std::unique_ptr<CapsuleRegion> _capsule;
    };

    TEST_SUITE("CapsuleRegionSpec")
    {
        TEST_CASE_FIXTURE(CapsuleRegionSpec, "ContainsWhatIsWithinReachOfItsSegment")
        {
            Vector3 middle(10.0f, 5.0f, 10.0f);
            Vector3 onSide(12.0f, 5.0f, 10.0f);
            Vector3 insideTheCap(11.0f, 9.0f, 10.0f);
            Vector3 justOutsideTheSide(13.0f, 5.0f, 10.0f);
            Vector3 boundingBoxCorner(12.0f, 9.0f, 12.0f);

            CHECK(_capsule->IsInRegion(middle) == true);
            CHECK_MESSAGE(_capsule->IsInRegion(onSide) == true, "the edge counts as inside");
            CHECK_MESSAGE(_capsule->IsInRegion(insideTheCap) == true, "the cap reaches above a flat top");
            CHECK(_capsule->IsInRegion(justOutsideTheSide) == false);
            CHECK_MESSAGE(_capsule->IsInRegion(boundingBoxCorner) == false, "the corner of the bounding box is outside");
        }

        TEST_CASE_FIXTURE(CapsuleRegionSpec, "ContainsNothingBeyondTheCaps")
        {
            Vector3 topOfTheUpperCap(10.0f, 10.0f, 10.0f);
            Vector3 aboveTheUpperCap(10.0f, 11.0f, 10.0f);
            Vector3 belowTheLowerCap(10.0f, -1.0f, 10.0f);

            CHECK_MESSAGE(_capsule->IsInRegion(topOfTheUpperCap) == true, "the tip of the cap counts as inside");
            CHECK(_capsule->IsInRegion(aboveTheUpperCap) == false);
            CHECK(_capsule->IsInRegion(belowTheLowerCap) == false);
        }

        TEST_CASE_FIXTURE(CapsuleRegionSpec, "ContainsItsSurfaceFarFromTheWorldsOriginOnceTurned")
        {
            // The segment runs from 3 below the middle to 3 above it. Six points around the side at its bottom, its
            // middle and its top, the tip of each cap, and a point halfway down each cap.
            float halfwayDownACap = 2.0f / std::sqrt(2.0f);
            std::vector<Vector3> onTheBoundary = {
                Vector3(0.0f, 5.0f, 0.0f), Vector3(0.0f, -5.0f, 0.0f),
                Vector3(halfwayDownACap, 3.0f + halfwayDownACap, 0.0f),
                Vector3(0.0f, -3.0f - halfwayDownACap, -halfwayDownACap),
            };

            for (float height : {-3.0f, 0.0f, 3.0f})
            {
                for (int step = 0; step < 6; step++)
                {
                    float angle = static_cast<float>(step) * std::numbers::pi_v<float> / 3.0f;

                    onTheBoundary.push_back(Vector3(2.0f * std::cos(angle), height, 2.0f * std::sin(angle)));
                }
            }

            RegionSpecHelpers::AssertItsBoundaryHoldsFarFromTheWorldsOrigin(*_capsule, onTheBoundary);
        }

        TEST_CASE_FIXTURE(CapsuleRegionSpec, "HoldsItsSurfaceWithinAMillimeter")
        {
            Vector3 alongX(1.0f, 0.0f, 0.0f);
            Vector3 up(0.0f, 1.0f, 0.0f);
            Vector3 down(0.0f, -1.0f, 0.0f);

            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_capsule, alongX * 2.0f, alongX);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_capsule, up * 5.0f, up);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_capsule, down * 5.0f, down);
        }

        TEST_CASE_FIXTURE(CapsuleRegionSpec, "HoldsAPositionExactlyTheTolerancePastItsSide")
        {
            // At the world's origin and unturned, a position comes into the capsule's own coordinates unchanged, so this
            // one, beside the middle of the segment at the radius and the tolerance added in float, has exactly the squared
            // distance the capsule compares with, which only an inclusive comparison holds.
            Vector3 exactlyTheTolerancePast(2.0f + 0.001f, 0.0f, 0.0f);

            _capsule->SetOrigin(Vector3::Zero);

            CHECK(_capsule->IsInRegion(exactlyTheTolerancePast) == true);
        }

        TEST_CASE_FIXTURE(CapsuleRegionSpec, "HoldsItsTipsWithinAMillimeterInTheWorldAtAnyScale")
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

                // A distance from the segment mixes all three axes, so the tolerance is taken along the axis with the smallest
                // scale, up in each case here, and is 1 mm in the world out from either tip.
                Vector3 up(0.0f, 1.0f, 0.0f);
                Vector3 down(0.0f, -1.0f, 0.0f);

                _capsule->SetRotation(RegionSpecHelpers::AwkwardTurn());
                _capsule->SetScale(Vector3(scaleX, scaleY, scaleZ));

                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_capsule, up * 5.0f, up);
                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_capsule, down * 5.0f, down);
            }
        }

        TEST_CASE_FIXTURE(CapsuleRegionSpec, "SamplesInsideItself")
        {
            RegionSpecHelpers::AssertEverySampleLandsInside(*_capsule);
        }

        TEST_CASE_FIXTURE(CapsuleRegionSpec, "SpreadsSamplesIntoItsCaps")
        {
            // HalfHeight 5 and Radius 2 leave a segment reaching 3 either side of the middle at y = 5. A sample above y = 8
            // is then in the upper cap and one below y = 2 in the lower. A sampler that guessed only in the eighth of its
            // box past Origin would still land every sample inside the capsule and none in the lower cap, so the test asks
            // for a sample in each cap. Each cap is 2/13 of the capsule, so the chance that 200 uniform samples all miss a
            // given cap is (11/13) to the 200th, about 3 in 10 to the 15th.
            const int sampleCount = 200;

            bool sawInTheUpperCap = false;
            bool sawInTheLowerCap = false;

            for (int sampleIndex = 0; sampleIndex < sampleCount; sampleIndex++)
            {
                // Port only: the local the C# declares inside the call as out Vector3 position.
                Vector3 position;
                _capsule->TryGetRandomPosition(position);

                sawInTheUpperCap |= position.GetY() > 8.0f;
                sawInTheLowerCap |= position.GetY() < 2.0f;
            }

            CHECK(sawInTheUpperCap == true);
            CHECK(sawInTheLowerCap == true);
        }

        TEST_CASE_FIXTURE(CapsuleRegionSpec, "FollowsItsOriginTarget")
        {
            // The capsule is built at the default Origin, so the target's position alone places it. Each point lies 1 to
            // the side of the position it is named for and level with it. The answers then turn on where the capsule
            // stands and not on how far its segment reaches.
            Vector3 besideTheFirstPosition(101.0f, 0.0f, 100.0f);
            Vector3 besideTheSecondPosition(201.0f, 0.0f, 200.0f);
            Vector3 besideTheWorldsOrigin(1.0f, 0.0f, 0.0f);

            // Port: the capsule owns the target, and the test keeps a pointer to move it.
            auto ownedTarget = std::make_unique<PositionTarget>();
            ownedTarget->SetPosition(Vector3(100.0f, 0.0f, 100.0f));
            PositionTarget* target = ownedTarget.get();

            CapsuleRegion capsule;
            capsule.SetHalfHeight(3.0f);
            capsule.SetRadius(2.0f);
            capsule.SetOriginTarget(std::move(ownedTarget));

            CHECK(capsule.IsInRegion(besideTheFirstPosition) == true);
            CHECK_MESSAGE(capsule.IsInRegion(besideTheWorldsOrigin) == false, "where it stands without the target");

            target->SetPosition(Vector3(200.0f, 0.0f, 200.0f));

            CHECK(capsule.IsInRegion(besideTheSecondPosition) == true);
        }

        TEST_CASE_FIXTURE(CapsuleRegionSpec, "ReachesAlongItsSegmentOnceTilted")
        {
            // Pitched a quarter turn, the capsule's up lies along the world's Z. A point 4 from the middle along the tilt
            // is 1 past the segment's end and inside the cap. A point 4 above the middle is 4 from the segment.
            Vector3 inTheCapAlongTheTilt(10.0f, 5.0f, 14.0f);
            Vector3 aboveTheMiddle(10.0f, 9.0f, 10.0f);

            _capsule->SetRotation(Rotation::FromEulerAngles(90.0f, 0.0f, 0.0f));

            CHECK(_capsule->IsInRegion(inTheCapAlongTheTilt) == true);
            CHECK_MESSAGE(_capsule->IsInRegion(aboveTheMiddle) == false, "the upright capsule holds it");
        }

        TEST_CASE_FIXTURE(CapsuleRegionSpec, "MeasuresItsHalfHeightWithItsCaps")
        {
            // HalfHeight 5 and Radius 1 leave a segment reaching 4 either way, so the tip of the upper cap is 5 above the
            // middle. A segment reaching HalfHeight would put the tip at 6.
            Vector3 justUnderTheTip(0.0f, 4.9f, 0.0f);
            Vector3 justOverTheTip(0.0f, 5.1f, 0.0f);

            CapsuleRegion capsule;
            capsule.SetHalfHeight(5.0f);
            capsule.SetRadius(1.0f);

            CHECK(capsule.IsInRegion(justUnderTheTip) == true);
            CHECK(capsule.IsInRegion(justOverTheTip) == false);
        }

        TEST_CASE_FIXTURE(CapsuleRegionSpec, "SamplesInsideItselfOnceTilted")
        {
            _capsule->SetRotation(Rotation::FromEulerAngles(45.0f, 0.0f, 0.0f));

            RegionSpecHelpers::AssertEverySampleLandsInside(*_capsule);
        }

        TEST_CASE_FIXTURE(CapsuleRegionSpec, "ActsAsABallWhenItsHalfHeightIsUnderItsRadius")
        {
            // HalfHeight 1 under Radius 2 leaves no segment, so the capsule is the ball of radius 2. About a sixth of that
            // ball lies above y = 1, where a sample box reaching only HalfHeight never puts a sample.
            const int sampleCount = 200;

            Vector3 justInsideTheBall(0.0f, 1.9f, 0.0f);
            Vector3 justOutsideTheBall(0.0f, 2.1f, 0.0f);

            CapsuleRegion capsule;
            capsule.SetHalfHeight(1.0f);
            capsule.SetRadius(2.0f);
            capsule.SetRandomSource(*_randomSource);

            bool sawAboveTheHalfHeight = false;

            for (int sampleIndex = 0; sampleIndex < sampleCount; sampleIndex++)
            {
                // Port only: the local the C# declares inside the call as out Vector3 position.
                Vector3 position;
                capsule.TryGetRandomPosition(position);

                sawAboveTheHalfHeight |= position.GetY() > 1.0f;
            }

            CHECK(capsule.IsInRegion(justInsideTheBall) == true);
            CHECK(capsule.IsInRegion(justOutsideTheBall) == false);
            CHECK_MESSAGE(sawAboveTheHalfHeight == true, "a sample lies above y = 1");
        }

        TEST_CASE_FIXTURE(CapsuleRegionSpec, "ReadsANegativeRadiusAsItsSize")
        {
            // Stored as given, a Radius of -1 would lengthen the segment to HalfHeight minus -1, 3 either side of the
            // middle, so the capsule would reach 4 up its axis while its sample box reaches 2. Read as its size, it
            // reaches 2, as a capsule of Radius 1 does.
            Vector3 nearTheTip(0.0f, 1.9f, 0.0f);
            Vector3 pastTheTip(0.0f, 2.1f, 0.0f);

            CapsuleRegion capsule;
            capsule.SetHalfHeight(2.0f);
            capsule.SetRadius(-1.0f);

            CHECK(capsule.GetRadius() == 1.0f);
            CHECK(capsule.IsInRegion(nearTheTip) == true);
            CHECK_MESSAGE(capsule.IsInRegion(pastTheTip) == false, "a Radius of -1 stored as given reaches 4 up its axis");
        }
    }
}
