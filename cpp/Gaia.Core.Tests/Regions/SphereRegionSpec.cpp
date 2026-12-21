#include <cmath>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <doctest.h>

#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Regions/RegionBase.h>
#include <Regions/SphereRegion.h>
#include <Services/Random/FixedRandomSource.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Spatial/Rotation.h>
#include <Spatial/Transform.h>
#include <Spatial/Vector3.h>
#include <Targets/PositionTarget.h>
#include <Targets/SelfTarget.h>
#include <Targets/TargetBase.h>

#include "Helpers/LoadingSpecHelpers.h"
#include "Helpers/RecordingLogSink.h"
#include "Helpers/SpecSupport.h"
#include "Regions/RegionSpecHelpers.h"

namespace Gaia::Core::Tests::Regions
{
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Regions::RegionBase;
    using Gaia::Core::Regions::SphereRegion;
    using Gaia::Core::Services::Random::FixedRandomSource;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Transform;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Targets::PositionTarget;
    using Gaia::Core::Targets::SelfTarget;
    using Gaia::Core::Targets::TargetBase;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;

    /// <summary>Covers <see cref="SphereRegion" />.</summary>
    class SphereRegionSpec
    {
    public:
        SphereRegionSpec()
        {
            BuildRegion();
        }

        void BuildRegion()
        {
            _randomSource = std::make_unique<Xoshiro128RandomSource>(12345);
            _logSink = std::make_unique<RecordingLogSink>();

            _sphere = std::make_unique<SphereRegion>();
            _sphere->SetOrigin(Vector3(10.0f, 0.0f, 10.0f));
            _sphere->SetRadius(5.0f);
            _sphere->SetRandomSource(*_randomSource);
        }

    protected:
        std::unique_ptr<Xoshiro128RandomSource> _randomSource;
        std::unique_ptr<RecordingLogSink> _logSink;

        // Port only: the source ReportsNoPositionWhenEveryGuessMisses hands the sphere, owned here and declared before
        // the sphere, which only refers to it.
        std::unique_ptr<FixedRandomSource> _zeroRoll;

        std::unique_ptr<SphereRegion> _sphere;

        /// <summary>A target at a fixed position that counts how often it is asked for a position or a transform.</summary>
        class CountingTarget final : public TargetBase
        {
        private:
            Vector3 _position;

        public:
            /// <summary>Creates a target that answers the given position and has not yet been asked.</summary>
            CountingTarget(Vector3 position)
            {
                _position = position;
            }

            /// <summary>How many times TryGetPosition and TryGetTransform have been called, between them.</summary>
            int GetAskCount() const
            {
                return _askCount;
            }

        private:
            /// <summary>How many times TryGetPosition and TryGetTransform have been called, between them.</summary>
            void SetAskCount(int value)
            {
                _askCount = value;
            }

        public:
            /// <inheritdoc />
            bool TryGetPosition(Vector3& position) override
            {
                SetAskCount(GetAskCount() + 1);
                position = _position;
                return true;
            }

            /// <inheritdoc />
            /// <remarks>Answers without calling TryGetPosition, so a request for the transform counts once.</remarks>
            bool TryGetTransform(Transform& transform) override
            {
                SetAskCount(GetAskCount() + 1);
                transform = Transform::Identity().WithOrigin(_position);
                return true;
            }

        private:
            // Backing field of the auto-property above.
            int _askCount = 0;

        public:
            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "CountingTarget";
            }
        };
    };

    TEST_SUITE("SphereRegionSpec")
    {
        TEST_CASE_FIXTURE(SphereRegionSpec, "ContainsWhatIsWithinItsRadius")
        {
            Vector3 origin(10.0f, 0.0f, 10.0f);
            Vector3 onEdge(10.0f, 5.0f, 10.0f);
            Vector3 justOutside(10.0f, 6.0f, 10.0f);
            Vector3 boundingCubeCorner(13.0f, 3.0f, 13.0f);

            CHECK(_sphere->IsInRegion(origin) == true);
            CHECK_MESSAGE(_sphere->IsInRegion(onEdge) == true, "the edge counts as inside");
            CHECK(_sphere->IsInRegion(justOutside) == false);
            CHECK_MESSAGE(_sphere->IsInRegion(boundingCubeCorner) == false, "the corner of the bounding cube is outside");
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "TakesHeightIntoAccount")
        {
            Vector3 farAboveOrigin(10.0f, 100.0f, 10.0f);

            CHECK(_sphere->IsInRegion(farAboveOrigin) == false);
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "ContainsItsSurfaceFarFromTheWorldsOriginOnceTurned")
        {
            // Where each of the ball's own axes meets its surface, and where each of the eight diagonals between them does.
            float alongADiagonal = 5.0f / std::sqrt(3.0f);
            std::vector<Vector3> onTheBoundary = {
                Vector3(5.0f, 0.0f, 0.0f), Vector3(-5.0f, 0.0f, 0.0f), Vector3(0.0f, 5.0f, 0.0f), Vector3(0.0f, -5.0f, 0.0f),
                Vector3(0.0f, 0.0f, 5.0f), Vector3(0.0f, 0.0f, -5.0f),
            };

            for (float x : {-alongADiagonal, alongADiagonal})
            {
                for (float y : {-alongADiagonal, alongADiagonal})
                {
                    for (float z : {-alongADiagonal, alongADiagonal})
                    {
                        onTheBoundary.push_back(Vector3(x, y, z));
                    }
                }
            }

            RegionSpecHelpers::AssertItsBoundaryHoldsFarFromTheWorldsOrigin(*_sphere, onTheBoundary);
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "HoldsItsSurfaceWithinAMillimeter")
        {
            Vector3 alongX(1.0f, 0.0f, 0.0f);
            Vector3 up(0.0f, 1.0f, 0.0f);
            Vector3 againstZ(0.0f, 0.0f, -1.0f);

            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_sphere, alongX * 5.0f, alongX);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_sphere, up * 5.0f, up);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_sphere, againstZ * 5.0f, againstZ);
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "ReachesAsFarWithANegativeRadius")
        {
            // A negative radius reaches as far as its size, so the tolerance is added to that size. Added to the negative
            // value, it would pull the surface in.
            Vector3 alongX(1.0f, 0.0f, 0.0f);

            _sphere->SetRadius(-5.0f);

            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_sphere, alongX * 5.0f, alongX);
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "HoldsItsSurfaceWithinAMillimeterInTheWorldAtAnyScale")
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

                // A distance from the middle mixes all three axes, so the tolerance is taken along the axis with the smallest
                // scale, up in each case here, and is 1 mm in the world along it. Along an axis scaled further it is more.
                Vector3 up(0.0f, 1.0f, 0.0f);
                Vector3 down(0.0f, -1.0f, 0.0f);

                _sphere->SetRotation(RegionSpecHelpers::AwkwardTurn());
                _sphere->SetScale(Vector3(scaleX, scaleY, scaleZ));

                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_sphere, up * 5.0f, up);
                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_sphere, down * 5.0f, down);
            }
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "HoldsItsSurfaceWithinAMillimeterAlongWhicheverAxisIsScaledLeast")
        {
            // Port: the two [TestCase] rows, each run in turn as scaleX, scaleY, scaleZ, axisX, axisY and axisZ. Each
            // row starts with BuildRegion, as NUnit runs SetUp before each row.
            struct Row
            {
                float scaleX;
                float scaleY;
                float scaleZ;
                float axisX;
                float axisY;
                float axisZ;
            };
            const Row rows[] = {{0.5f, 2.0f, 8.0f, 1.0f, 0.0f, 0.0f}, {8.0f, 2.0f, 0.5f, 0.0f, 0.0f, 1.0f}};

            for (const Row& row : rows)
            {
                float scaleX = row.scaleX;
                float scaleY = row.scaleY;
                float scaleZ = row.scaleZ;
                float axisX = row.axisX;
                float axisY = row.axisY;
                float axisZ = row.axisZ;
                CAPTURE(scaleX);
                CAPTURE(scaleY);
                CAPTURE(scaleZ);
                CAPTURE(axisX);
                CAPTURE(axisY);
                CAPTURE(axisZ);

                BuildRegion();

                // The smallest scale lies on X in the first case and on Z in the second, where
                // HoldsItsSurfaceWithinAMillimeterInTheWorldAtAnyScale has it on up, so the tolerance taken along the axis with
                // the smallest scale is pinned on all three axes, 1 mm in the world along each when it is the one scaled least.
                Vector3 axis(axisX, axisY, axisZ);

                _sphere->SetRotation(RegionSpecHelpers::AwkwardTurn());
                _sphere->SetScale(Vector3(scaleX, scaleY, scaleZ));

                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_sphere, axis * 5.0f, axis);
                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_sphere, axis * -5.0f, axis * -1.0f);
            }
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "HoldsAPositionExactlyTheTolerancePastItsSurface")
        {
            // At the world's origin and unturned, a position comes into the ball's own coordinates unchanged, so this one,
            // at the radius and the tolerance added in float, has exactly the squared length the ball compares with, which
            // only an inclusive comparison holds.
            Vector3 exactlyTheTolerancePast(5.0f + 0.001f, 0.0f, 0.0f);

            _sphere->SetOrigin(Vector3::Zero);

            CHECK(_sphere->IsInRegion(exactlyTheTolerancePast) == true);
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "SamplesInsideItself")
        {
            RegionSpecHelpers::AssertEverySampleLandsInside(*_sphere);
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "SamplesBelowItsOriginAlongEveryAxis")
        {
            // A sampler that guessed from zero to Radius along each axis would still land every sample inside the ball, in
            // the eighth of it past Origin, so the test asks for a sample below Origin on each axis. The chance that fifty
            // uniform samples all lie past Origin on one axis is one in 2 to the 50th.
            bool sawBelowOriginAlongX = false;
            bool sawBelowOriginAlongY = false;
            bool sawBelowOriginAlongZ = false;

            for (int sampleIndex = 0; sampleIndex < RegionSpecHelpers::SampleCount; sampleIndex++)
            {
                // Port only: the local the C# declares inside the call as out Vector3 position.
                Vector3 position;
                _sphere->TryGetRandomPosition(position);

                sawBelowOriginAlongX |= position.GetX() < 10.0f;
                sawBelowOriginAlongY |= position.GetY() < 0.0f;
                sawBelowOriginAlongZ |= position.GetZ() < 10.0f;
            }

            CHECK(sawBelowOriginAlongX == true);
            CHECK(sawBelowOriginAlongY == true);
            CHECK(sawBelowOriginAlongZ == true);
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "SpreadsItsSamplesEvenlyThroughItsVolume")
        {
            // An eighth of the ball's volume lies within half its Radius of Origin, and 0.488 of it lies more than 4 from
            // Origin, in the shell the outer fifth of the Radius makes. Guesses from a box half as wide as the one around
            // the ball land inside every time. They put about half the samples within half the Radius and almost none in
            // the shell. Each window is about five spreads of 2,000 samples either side of the fraction expected, so a
            // uniform pick falls outside one with a chance under one in a million. The seeded source draws the same 2,000
            // every run. The capsule and the convex hull guess through the same TryRejectionSample.
            const int sampleCount = 2000;
            Vector3 origin(10.0f, 0.0f, 10.0f);
            int withinHalfTheRadius = 0;
            int inTheOuterShell = 0;

            for (int sampleIndex = 0; sampleIndex < sampleCount; sampleIndex++)
            {
                // Port only: the local the C# declares inside the call as out Vector3 position.
                Vector3 position;
                _sphere->TryGetRandomPosition(position);

                float squaredDistance = (position - origin).GetSquaredMagnitude();

                withinHalfTheRadius += squaredDistance <= 6.25f ? 1 : 0;
                inTheOuterShell += squaredDistance > 16.0f ? 1 : 0;
            }

            // Port: each share is taken into a local, since Is.InRange compares the one value with both bounds.
            float withinHalfTheRadiusShare = static_cast<float>(withinHalfTheRadius) / static_cast<float>(sampleCount);
            float inTheOuterShellShare = static_cast<float>(inTheOuterShell) / static_cast<float>(sampleCount);
            CHECK_MESSAGE((withinHalfTheRadiusShare >= 0.085f && withinHalfTheRadiusShare <= 0.165f),
                          "within half the Radius of Origin");
            CHECK_MESSAGE((inTheOuterShellShare >= 0.43f && inTheOuterShellShare <= 0.55f), "more than 4 from Origin");
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "ReportsNoPositionWhenEveryGuessMisses")
        {
            // A source that always gives 0 guesses the lowest corner of the ball's box, about 8.7 from Origin and outside
            // the ball, so every attempt misses and the search has to give up.
            // Port only: the source the C# makes with new in the assignment, which the fixture owns, since the sphere
            // only refers to it.
            _zeroRoll = std::make_unique<FixedRandomSource>(0.0f);
            _sphere->SetRandomSource(*_zeroRoll);

            // Port only: the local the C# discards as out _.
            Vector3 position;
            CHECK(_sphere->TryGetRandomPosition(position) == false);
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "ContainsNothingWhenItsOriginTargetHasNoPosition")
        {
            Vector3 initialOrigin(10.0f, 0.0f, 10.0f);

            auto target = std::make_unique<SelfTarget>();
            _sphere->SetOriginTarget(std::move(target));

            // Port only: the local the C# discards as out _.
            Vector3 position;
            CHECK(_sphere->IsInRegion(initialOrigin) == false);
            CHECK(_sphere->TryGetRandomPosition(position) == false);
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "LoadsItsGeometryAndOriginTarget")
        {
            constexpr std::string_view snippet =
                "<Region Type=\"Sphere\" Radius=\"5\">\n"
                "    <OriginTarget Type=\"Position\" Position=\"(100, 0, 100)\"/>\n"
                "</Region>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            SphereRegion loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetRadius() == 5.0f);
            CHECK((loaded.GetOriginTarget() != nullptr &&
                   loaded.GetOriginTarget()->GetTypeName() == "PositionTarget"));
            CHECK_MESSAGE(loaded.IsInRegion(Vector3(102.0f, 0.0f, 102.0f)) == true,
                          "containment follows the loaded origin target, and no Origin need be written");
            CHECK(loaded.IsInRegion(Vector3(2.0f, 0.0f, 2.0f)) == false);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "FollowsItsOriginTargetAsItMoves")
        {
            // The target's transform is read at every query rather than once when the target is set, so the ball is
            // around the target's new position once the target has moved.
            constexpr std::string_view snippet =
                "<Region Type=\"Sphere\" Radius=\"5\">\n"
                "    <OriginTarget Type=\"Position\" Position=\"(100, 0, 100)\"/>\n"
                "</Region>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;
            Vector3 nearTheFirstPosition(102.0f, 0.0f, 102.0f);
            Vector3 nearTheSecondPosition(202.0f, 0.0f, 202.0f);

            SphereRegion loaded;
            REQUIRE(loaded.Init(creationData) == true);

            // Port: the cast is static, since the port has no RTTI and the factory made a PositionTarget.
            auto* target = static_cast<PositionTarget*>(loaded.GetOriginTarget());
            target->SetPosition(Vector3(200.0f, 0.0f, 200.0f));

            CHECK(loaded.IsInRegion(nearTheSecondPosition) == true);
            CHECK_MESSAGE(loaded.IsInRegion(nearTheFirstPosition) == false,
                          "where the target stood when it was loaded");
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "RefusesASecondOriginTarget")
        {
            constexpr std::string_view snippet =
                "<Region Type=\"Sphere\" Radius=\"5\">\n"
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

        TEST_CASE_FIXTURE(SphereRegionSpec, "ScalesIntoAnEllipsoid")
        {
            Vector3 nearTheStretchedTop(0.0f, 1.9f, 0.0f);
            Vector3 asFarAlongItsRight(1.9f, 0.0f, 0.0f);

            SphereRegion ball;
            ball.SetRadius(1.0f);
            ball.SetScale(Vector3(1.0f, 2.0f, 1.0f));

            CHECK(ball.IsInRegion(nearTheStretchedTop) == true);
            CHECK(ball.IsInRegion(asFarAlongItsRight) == false);
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "LoadsItsScaleAndAbsoluteScale")
        {
            // The ellipsoid above, loaded. (0, 1.9, 0) comes in at 0.95 up and (1.9, 0, 0) at 1.9 along its right.
            constexpr std::string_view snippet =
                "<Region Type=\"Sphere\" Radius=\"1\" Scale=\"(1, 2, 1)\" AbsoluteScale=\"true\"/>";
            Vector3 nearTheStretchedTop(0.0f, 1.9f, 0.0f);
            Vector3 asFarAlongItsRight(1.9f, 0.0f, 0.0f);
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            // Port only: the local the C# declares inside the call as out RegionBase? loaded.
            std::unique_ptr<RegionBase> loaded;
            bool wasCreated = creationData.GetFactories().GetRegions().TryCreate(creationData, loaded);

            CHECK(wasCreated == true);
            CHECK((loaded != nullptr && loaded->GetScale() == Vector3(1.0f, 2.0f, 1.0f)));
            CHECK((loaded != nullptr && loaded->GetAbsoluteScale()) == true);
            CHECK((loaded != nullptr && loaded->GetAbsoluteRotation() == false));
            CHECK((loaded != nullptr && loaded->IsInRegion(nearTheStretchedTop)) == true);
            CHECK((loaded != nullptr && loaded->IsInRegion(asFarAlongItsRight) == false));
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "RefusesAMalformedScaleFlagOrTarget")
        {
            // Each read reports what it could not read, so the load stops there rather than placing the ball with a
            // value that was never written. A Scale written as one number, as a uniform scale might be, is the
            // likeliest.
            // Port: the C# array of (string snippet, string[] reports) tuples is a vector of pairs.
            std::vector<std::pair<std::string, StringList>> catalog = {
                {"<Region Type=\"Sphere\" Radius=\"1\" Scale=\"2\"/>",
                 {
                     "Error guard.xml Line 1, the Region element's Scale is not a tuple like (0, 1.5, 300), it reads "
                     "\"2\"",
                 }},
                {"<Region Type=\"Sphere\" Radius=\"1\" AbsoluteRotation=\"yes\"/>",
                 {
                     "Error guard.xml Line 1, the Region element's AbsoluteRotation is not true or false, it reads "
                     "\"yes\"",
                 }},
                {"<Region Type=\"Sphere\" Radius=\"1\" AbsoluteScale=\"yes\"/>",
                 {
                     "Error guard.xml Line 1, the Region element's AbsoluteScale is not true or false, it reads "
                     "\"yes\"",
                 }},
                {"<Region Type=\"Sphere\" Radius=\"1\">\n    <OriginTarget Type=\"Position\"/>\n</Region>",
                 {
                     "Error guard.xml Line 2, the OriginTarget element has no Position attribute",
                     "Error guard.xml Line 2, the OriginTarget element's type Position failed to initialize",
                 }},
            };

            for (const auto& [snippet, reports] : catalog)
            {
                RecordingLogSink logSink;
                // Port: the parsed snippet holds the creation data and the node and factory set it points at.
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, logSink);
                AiCreationData& creationData = parsed.CreationData;

                SphereRegion loaded;

                CHECK_MESSAGE(loaded.Init(creationData) == false, snippet);
                CHECK_MESSAGE(logSink.GetEntries() == reports, snippet);
            }
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "HoldsAMillimeterPastItsSurfaceAtALoadedScale")
        {
            // Scaled to 2, the ball's surface is 2 from its middle, and the tolerance of 1 millimeter in the world is
            // half a millimeter in its own units. A tolerance left at 1 millimeter in its own units would hold 2
            // millimeters past the surface in the world, and (2.0015, 0, 0) with it.
            constexpr std::string_view snippet = "<Region Type=\"Sphere\" Radius=\"1\" Scale=\"(2, 2, 2)\"/>";
            Vector3 halfAMillimeterPast(2.0005f, 0.0f, 0.0f);
            Vector3 oneAndAHalfMillimetersPast(2.0015f, 0.0f, 0.0f);
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            SphereRegion loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.IsInRegion(halfAMillimeterPast) == true);
            CHECK(loaded.IsInRegion(oneAndAHalfMillimetersPast) == false);
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "ContainsTheSameBallWhateverItsRotation")
        {
            // A turn about all three axes leaves rounding in every coordinate of a position brought in, so each
            // point stands at least 0.1 clear of the edge.
            Vector3 insideAlongX(14.9f, 0.0f, 10.0f);
            Vector3 insideBelow(10.0f, -4.9f, 10.0f);
            Vector3 insideOffTheAxes(13.0f, 2.0f, 13.0f);
            Vector3 outsideAlongZ(10.0f, 0.0f, 15.1f);
            Vector3 outsideAbove(10.0f, 5.1f, 10.0f);
            Vector3 boundingCubeCorner(13.0f, 3.0f, 13.0f);

            _sphere->SetRotation(Rotation::FromEulerAngles(30.0f, 45.0f, 60.0f));

            CHECK(_sphere->IsInRegion(insideAlongX) == true);
            CHECK(_sphere->IsInRegion(insideBelow) == true);
            CHECK(_sphere->IsInRegion(insideOffTheAxes) == true);
            CHECK(_sphere->IsInRegion(outsideAlongZ) == false);
            CHECK(_sphere->IsInRegion(outsideAbove) == false);
            CHECK(_sphere->IsInRegion(boundingCubeCorner) == false);
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "AsksItsTargetOncePerSample")
        {
            // A ball fills just over half the cube around it, so a sphere that asked its target for each guess would ask
            // nearly twice per sample. The count holds whatever the guesses are.
            const int sampleCount = 100;

            // Port: the sphere owns the target, and the test keeps a pointer to read it.
            auto ownedTarget = std::make_unique<CountingTarget>(Vector3(10.0f, 0.0f, 10.0f));
            CountingTarget* target = ownedTarget.get();
            _sphere->SetOriginTarget(std::move(ownedTarget));

            for (int sampleIndex = 0; sampleIndex < sampleCount; sampleIndex++)
            {
                // Port only: the local the C# discards as out _.
                Vector3 position;
                _sphere->TryGetRandomPosition(position);
            }

            CHECK(target->GetAskCount() == sampleCount);
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "KeepsItsScaleWhenItsRotationIsSet")
        {
            // A yaw turns the ball about its own up, so the stretched top stays where it is while the scale is kept.
            Vector3 nearTheStretchedTop(0.0f, 1.9f, 0.0f);

            SphereRegion ball;
            ball.SetRadius(1.0f);
            ball.SetScale(Vector3(1.0f, 2.0f, 1.0f));
            ball.SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));

            CHECK(ball.IsInRegion(nearTheStretchedTop) == true);
        }

        TEST_CASE_FIXTURE(SphereRegionSpec, "KeepsItsScaleWhenItsOriginIsSet")
        {
            // The move keeps the stretch, so the top is still 2 above the new middle.
            Vector3 nearTheStretchedTop(10.0f, 1.9f, 10.0f);

            SphereRegion ball;
            ball.SetRadius(1.0f);
            ball.SetScale(Vector3(1.0f, 2.0f, 1.0f));
            ball.SetOrigin(Vector3(10.0f, 0.0f, 10.0f));

            CHECK(ball.IsInRegion(nearTheStretchedTop) == true);
        }
    }
}
