#include <cmath>
#include <memory>
#include <numbers>
#include <string_view>
#include <vector>

#include <doctest.h>

#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Regions/CylinderRegion.h>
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
    using Gaia::Core::Regions::CylinderRegion;
    using Gaia::Core::Regions::RegionBase;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Targets::PositionTarget;
    using Gaia::Core::Targets::SelfTarget;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;

    /// <summary>Covers <see cref="CylinderRegion" />.</summary>
    class CylinderRegionSpec
    {
    public:
        CylinderRegionSpec()
        {
            BuildRegion();
        }

        void BuildRegion()
        {
            _randomSource = std::make_unique<Xoshiro128RandomSource>(12345);
            _logSink = std::make_unique<RecordingLogSink>();

            _cylinder = std::make_unique<CylinderRegion>();
            _cylinder->SetOrigin(InitialOrigin);
            _cylinder->SetRadius(5.0f);
            _cylinder->SetHalfHeight(1.5f);
            _cylinder->SetRandomSource(*_randomSource);
        }

    protected:
        static constexpr Vector3 InitialOrigin = Vector3(10.0f, 1.5f, 10.0f);

        std::unique_ptr<Xoshiro128RandomSource> _randomSource;
        std::unique_ptr<RecordingLogSink> _logSink;

        std::unique_ptr<CylinderRegion> _cylinder;
    };

    TEST_SUITE("CylinderRegionSpec")
    {
        TEST_CASE_FIXTURE(CylinderRegionSpec, "ContainsWhatIsWithinItsRadius")
        {
            Vector3 middle(10.0f, 1.0f, 10.0f);
            Vector3 onEdge(15.0f, 1.0f, 10.0f);
            Vector3 justOutside(16.0f, 1.0f, 10.0f);
            Vector3 boundingSquareCorner(14.0f, 1.0f, 14.0f);

            CHECK(_cylinder->IsInRegion(middle) == true);
            CHECK_MESSAGE(_cylinder->IsInRegion(onEdge) == true, "the edge counts as inside");
            CHECK(_cylinder->IsInRegion(justOutside) == false);
            CHECK_MESSAGE(_cylinder->IsInRegion(boundingSquareCorner) == false, "the bounding square's corner is outside");
        }

        TEST_CASE_FIXTURE(CylinderRegionSpec, "StopsAHalfHeightEitherSideOfItsOrigin")
        {
            Vector3 onTop(10.0f, 3.0f, 10.0f);
            Vector3 aboveTheTop(10.0f, 4.0f, 10.0f);
            Vector3 belowTheBottom(10.0f, -1.0f, 10.0f);

            CHECK_MESSAGE(_cylinder->IsInRegion(onTop) == true, "the top counts as inside");
            CHECK(_cylinder->IsInRegion(aboveTheTop) == false);
            CHECK(_cylinder->IsInRegion(belowTheBottom) == false);
        }

        TEST_CASE_FIXTURE(CylinderRegionSpec, "ContainsItsSurfaceFarFromTheWorldsOriginOnceTurned")
        {
            // Six points around the side at its bottom, its middle and its top, and three points on each of its ends.
            std::vector<Vector3> onTheBoundary = {
                Vector3(0.0f, 1.5f, 0.0f), Vector3(2.2f, 1.5f, -1.3f), Vector3(-3.1f, 1.5f, 2.4f),
                Vector3(0.0f, -1.5f, 0.0f), Vector3(-0.6f, -1.5f, 4.1f), Vector3(3.7f, -1.5f, -0.9f),
            };

            for (float height : {-1.5f, 0.0f, 1.5f})
            {
                for (int step = 0; step < 6; step++)
                {
                    float angle = static_cast<float>(step) * std::numbers::pi_v<float> / 3.0f;

                    onTheBoundary.push_back(Vector3(5.0f * std::cos(angle), height, 5.0f * std::sin(angle)));
                }
            }

            RegionSpecHelpers::AssertItsBoundaryHoldsFarFromTheWorldsOrigin(*_cylinder, onTheBoundary);
        }

        TEST_CASE_FIXTURE(CylinderRegionSpec, "HoldsItsSurfaceWithinAMillimeter")
        {
            Vector3 alongX(1.0f, 0.0f, 0.0f);
            Vector3 up(0.0f, 1.0f, 0.0f);
            Vector3 down(0.0f, -1.0f, 0.0f);

            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_cylinder, alongX * 5.0f, alongX);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_cylinder, up * 1.5f, up);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_cylinder, down * 1.5f, down);
        }

        TEST_CASE_FIXTURE(CylinderRegionSpec, "HoldsAPositionExactlyTheTolerancePastItsSideOrAnEnd")
        {
            // Port: the two [TestCase] rows, each run in turn as x and y. Each row starts with BuildRegion, as NUnit
            // runs SetUp before each row.
            struct Row
            {
                float x;
                float y;
            };
            const Row rows[] = {{5.0f + 0.001f, 0.0f}, {0.0f, 1.5f + 0.001f}};

            for (const Row& row : rows)
            {
                float x = row.x;
                float y = row.y;
                CAPTURE(x);
                CAPTURE(y);

                BuildRegion();

                // At the world's origin and unturned, a position comes into the cylinder's own coordinates unchanged, so this
                // one lies exactly where the cylinder's comparison of its side or its top falls, the radius or the half height
                // and the tolerance added in float, which only an inclusive comparison holds.
                Vector3 exactlyTheTolerancePast(x, y, 0.0f);

                _cylinder->SetOrigin(Vector3::Zero);

                CHECK(_cylinder->IsInRegion(exactlyTheTolerancePast) == true);
            }
        }

        TEST_CASE_FIXTURE(CylinderRegionSpec, "HoldsItsSurfaceWithinAMillimeterInTheWorldAtAnyScale")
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

                // The top and the bottom take the tolerance along local Y. A distance from the axis mixes local X and Z, so it
                // takes the tolerance along the one with the smaller scale, Z in each case here, and is 1 mm in the world along
                // it.
                Vector3 up(0.0f, 1.0f, 0.0f);
                Vector3 down(0.0f, -1.0f, 0.0f);
                Vector3 alongZ(0.0f, 0.0f, 1.0f);

                _cylinder->SetRotation(RegionSpecHelpers::AwkwardTurn());
                _cylinder->SetScale(Vector3(scaleX, scaleY, scaleZ));

                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_cylinder, up * 1.5f, up);
                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_cylinder, down * 1.5f, down);
                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_cylinder, alongZ * 5.0f, alongZ);
            }
        }

        TEST_CASE_FIXTURE(CylinderRegionSpec, "SamplesInsideItself")
        {
            RegionSpecHelpers::AssertEverySampleLandsInside(*_cylinder);
        }

        TEST_CASE_FIXTURE(CylinderRegionSpec, "SpreadsSamplesAlongItsHeight")
        {
            // A height pick from zero to HalfHeight would still land every sample inside the cylinder, none of them below
            // its middle at y = 1.5, so the test asks for a sample on each side of the middle. The chance that fifty
            // uniform samples all lie on a given side of the middle is one in 2 to the 50th.
            bool sawLowerHalf = false;
            bool sawUpperHalf = false;

            for (int sampleIndex = 0; sampleIndex < RegionSpecHelpers::SampleCount; sampleIndex++)
            {
                // Port only: the local the C# declares inside the call as out Vector3 position.
                Vector3 position;
                _cylinder->TryGetRandomPosition(position);

                sawLowerHalf |= position.GetY() < 1.5f;
                sawUpperHalf |= position.GetY() >= 1.5f;
            }

            CHECK(sawLowerHalf == true);
            CHECK(sawUpperHalf == true);
        }

        TEST_CASE_FIXTURE(CylinderRegionSpec, "LiesOnItsSideWithItsRotation")
        {
            // Pitched a quarter turn, the axis runs along the world's Z, so the height bound applies to Z and the disc
            // reaches up and down instead.
            Vector3 wellAboveTheOrigin(10.0f, 6.0f, 10.0f);
            Vector3 withinTheHalfHeightAlongZ(10.0f, 1.5f, 11.5f);
            Vector3 beyondTheHalfHeightAlongZ(10.0f, 1.5f, 12.0f);
            Vector3 insideBeforeTurning(14.0f, 1.5f, 12.0f);

            _cylinder->SetRotation(Rotation::FromEulerAngles(90.0f, 0.0f, 0.0f));

            CHECK(_cylinder->IsInRegion(wellAboveTheOrigin) == true);
            CHECK(_cylinder->IsInRegion(withinTheHalfHeightAlongZ) == true);
            CHECK(_cylinder->IsInRegion(beyondTheHalfHeightAlongZ) == false);
            CHECK(_cylinder->IsInRegion(insideBeforeTurning) == false);
        }

        TEST_CASE_FIXTURE(CylinderRegionSpec, "SamplesInsideItselfOnItsSide")
        {
            _cylinder->SetRotation(Rotation::FromEulerAngles(90.0f, 0.0f, 0.0f));

            RegionSpecHelpers::AssertEverySampleLandsInside(*_cylinder);
        }

        TEST_CASE_FIXTURE(CylinderRegionSpec, "CarriesItsOriginAsAnOffsetFromItsTarget")
        {
            // The fixture's Origin of (10, 1.5, 10) is an offset from the target, so the cylinder's middle is at
            // (110, 1.5, 110). The target's own position is 14 from the cylinder's axis, outside the cylinder of radius 5.
            Vector3 nearTheOffsetMiddle(112.0f, 1.5f, 110.0f);
            Vector3 besideTheTarget(102.0f, 0.0f, 100.0f);
            Vector3 nearTheSecondOffsetMiddle(212.0f, 1.5f, 210.0f);

            // Port: the cylinder owns the target, and the test keeps a pointer to move it.
            auto ownedTarget = std::make_unique<PositionTarget>();
            ownedTarget->SetPosition(Vector3(100.0f, 0.0f, 100.0f));
            PositionTarget* target = ownedTarget.get();
            _cylinder->SetOriginTarget(std::move(ownedTarget));

            CHECK_MESSAGE(_cylinder->IsInRegion(InitialOrigin) == false, "Origin alone no longer places the cylinder");
            CHECK(_cylinder->IsInRegion(nearTheOffsetMiddle) == true);
            CHECK_MESSAGE(_cylinder->IsInRegion(besideTheTarget) == false, "the target's position does not replace Origin");

            target->SetPosition(Vector3(200.0f, 0.0f, 200.0f));

            CHECK(_cylinder->IsInRegion(nearTheSecondOffsetMiddle) == true);
        }

        TEST_CASE_FIXTURE(CylinderRegionSpec, "ContainsNothingWhenItsOriginTargetHasNoPosition")
        {
            auto target = std::make_unique<SelfTarget>();
            _cylinder->SetOriginTarget(std::move(target));

            // Port only: the local the C# discards as out _.
            Vector3 position;
            CHECK(_cylinder->IsInRegion(InitialOrigin) == false);
            CHECK(_cylinder->TryGetRandomPosition(position) == false);
        }

        TEST_CASE_FIXTURE(CylinderRegionSpec, "LoadsItsGeometryAndOriginTarget")
        {
            constexpr std::string_view snippet =
                "<Region Type=\"Cylinder\" Radius=\"5\" HalfHeight=\"1.5\">\n"
                "    <OriginTarget Type=\"Position\" Position=\"(100, 0, 100)\"/>\n"
                "</Region>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            CylinderRegion loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetRadius() == 5.0f);
            CHECK(loaded.GetHalfHeight() == 1.5f);
            CHECK((loaded.GetOriginTarget() != nullptr &&
                   loaded.GetOriginTarget()->GetTypeName() == "PositionTarget"));
            CHECK_MESSAGE(loaded.IsInRegion(Vector3(102.0f, 1.0f, 102.0f)) == true,
                          "containment follows the loaded origin target, and no Origin need be written");
            CHECK(loaded.IsInRegion(Vector3(2.0f, 1.0f, 2.0f)) == false);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(CylinderRegionSpec, "RefusesASecondOriginTarget")
        {
            constexpr std::string_view snippet =
                "<Region Type=\"Cylinder\" Radius=\"5\" HalfHeight=\"1.5\">\n"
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
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 3, the Region element takes only one OriginTarget element",
                  });
        }

        TEST_CASE_FIXTURE(CylinderRegionSpec, "ReadsANegativeHalfHeightAsItsSize")
        {
            Vector3 belowTheMiddle(10.0f, 1.0f, 10.0f);

            _cylinder->SetHalfHeight(-1.5f);

            CHECK_MESSAGE(_cylinder->IsInRegion(belowTheMiddle) == true, "a HalfHeight of -1.5 stored as given holds nothing");
            CHECK(_cylinder->GetHalfHeight() == 1.5f);
        }
    }
}
