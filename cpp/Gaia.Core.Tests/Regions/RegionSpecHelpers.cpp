#include "Regions/RegionSpecHelpers.h"

#include <string>

#include <doctest.h>

#include <Spatial/Transform.h>

#include "Helpers/SpecSupport.h"

namespace Gaia::Core::Tests::Regions
{
    using Gaia::Core::Regions::PolygonRegionBase;
    using Gaia::Core::Regions::RegionBase;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Transform;
    using Gaia::Core::Spatial::Vector2;
    using Gaia::Core::Spatial::Vector3;
    using Helpers::IsWithin;

    const Rotation& RegionSpecHelpers::AwkwardTurn()
    {
        static const Rotation awkwardTurn = Rotation::FromEulerAngles(20.0f, 35.0f, 10.0f);
        return awkwardTurn;
    }

    void RegionSpecHelpers::AssertEverySampleLandsInside(RegionBase& region)
    {
        for (int sampleIndex = 0; sampleIndex < SampleCount; sampleIndex++)
        {
            // Port only: the local the C# declares inside the assert as out Vector3 position.
            Vector3 position;
            CHECK_MESSAGE(region.TryGetRandomPosition(position) == true,
                          ("sample " + std::to_string(sampleIndex) + " was not found"));
            CHECK_MESSAGE(region.IsInRegion(position) == true,
                          ("sample " + std::to_string(sampleIndex) + " at " + position.ToString() + " landed outside"));
        }
    }

    void RegionSpecHelpers::AssertItsBoundaryHoldsFarFromTheWorldsOrigin(RegionBase& region,
                                                                         const std::vector<Vector3>& boundary)
    {
        region.SetOrigin(FarFromTheWorldsOrigin);
        region.SetRotation(AwkwardTurn());

        Transform placement(region.GetOrigin(), region.GetRotation(), region.GetScale());

        for (Vector3 onTheBoundary : boundary)
        {
            Vector3 inTheWorld = placement.ToWorld(onTheBoundary);

            CHECK_MESSAGE(region.IsInRegion(inTheWorld) == true,
                          (onTheBoundary.ToString() + " is on the boundary, worked out to " + inTheWorld.ToString()));
        }
    }

    void RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(
        RegionBase& region,
        Vector3 onTheBoundary,
        Vector3 outward)
    {
        Transform placement(region.GetOrigin(), region.GetRotation(), region.GetScale());
        Vector3 halfAMillimeterOut = placement.ToWorld(onTheBoundary + outward * 0.0005f);
        Vector3 twoMillimetersOut = placement.ToWorld(onTheBoundary + outward * 0.002f);

        CHECK_MESSAGE(region.IsInRegion(halfAMillimeterOut) == true,
                      ("half a millimeter out from " + onTheBoundary.ToString()));
        CHECK_MESSAGE(region.IsInRegion(twoMillimetersOut) == false,
                      ("two millimeters out from " + onTheBoundary.ToString()));
    }

    void RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(
        RegionBase& region,
        Vector3 onTheBoundary,
        Vector3 outward)
    {
        Transform placement(region.GetOrigin(), region.GetRotation(), region.GetScale());
        Vector3 boundaryInTheWorld = placement.ToWorld(onTheBoundary);
        Vector3 outwardInTheWorld = placement.ToWorld(onTheBoundary + outward) - boundaryInTheWorld;
        Vector3 wayOut = outwardInTheWorld / outwardInTheWorld.GetMagnitude();
        Vector3 halfAMillimeterOut = boundaryInTheWorld + wayOut * 0.0005f;
        Vector3 twoMillimetersOut = boundaryInTheWorld + wayOut * 0.002f;

        CHECK_MESSAGE(region.IsInRegion(halfAMillimeterOut) == true,
                      ("half a millimeter out from " + onTheBoundary.ToString() + " at a scale of " +
                       region.GetScale().ToString()));
        CHECK_MESSAGE(region.IsInRegion(twoMillimetersOut) == false,
                      ("two millimeters out from " + onTheBoundary.ToString() + " at a scale of " +
                       region.GetScale().ToString()));
    }

    void RegionSpecHelpers::AssertNearly(Vector3 actual, Vector3 expected)
    {
        const float tolerance = 0.001f;

        CHECK(IsWithin(actual.GetX(), expected.GetX(), tolerance));
        CHECK(IsWithin(actual.GetY(), expected.GetY(), tolerance));
        CHECK(IsWithin(actual.GetZ(), expected.GetZ(), tolerance));
    }

    void RegionSpecHelpers::AddLShapedFootprint(PolygonRegionBase& region)
    {
        Vector2 lowerLeft(0.0f, 0.0f);
        Vector2 lowerRight(10.0f, 0.0f);
        Vector2 rightNotch(10.0f, 5.0f);
        Vector2 innerCorner(5.0f, 5.0f);
        Vector2 topNotch(5.0f, 10.0f);
        Vector2 upperLeft(0.0f, 10.0f);

        region.AddCorner(lowerLeft);
        region.AddCorner(lowerRight);
        region.AddCorner(rightNotch);
        region.AddCorner(innerCorner);
        region.AddCorner(topNotch);
        region.AddCorner(upperLeft);
    }
}
