#include "Spatial/MathHelpers.h"

#include <cmath>

#include "Porting/Numbers.h"

namespace Gaia::Core::Spatial
{
    using Services::Random::IRandomSource;

    float MathHelpers::SquaredReach(float radius, float tolerance)
    {
        float reach = Porting::Abs(radius) + tolerance;

        return reach * reach;
    }

    float MathHelpers::RandomInRange(IRandomSource& randomSource, float minInclusive, float maxExclusive)
    {
        return minInclusive + (maxExclusive - minInclusive) * randomSource.NextFloat();
    }

    Vector2 MathHelpers::RandomInDisc(IRandomSource& randomSource, float radius)
    {
        float distance = radius * std::sqrt(randomSource.NextFloat());
        float angle = randomSource.NextFloat() * 2.0f * std::numbers::pi_v<float>;

        return Vector2(distance * std::cos(angle), distance * std::sin(angle));
    }

    Vector3 MathHelpers::RandomInBox(IRandomSource& randomSource, Vector3 min, Vector3 max)
    {
        // Port: each pick is taken into a local first, since C++ leaves the order of a call's arguments open and C#
        // evaluates them left to right, picking X, then Y, then Z from the source.
        float x = RandomInRange(randomSource, min.GetX(), max.GetX());
        float y = RandomInRange(randomSource, min.GetY(), max.GetY());
        float z = RandomInRange(randomSource, min.GetZ(), max.GetZ());

        return Vector3(x, y, z);
    }
}
