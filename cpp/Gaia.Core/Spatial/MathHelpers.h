#pragma once

#include <numbers>

#include "Services/Random/IRandomSource.h"
#include "Spatial/Vector2.h"
#include "Spatial/Vector3.h"

namespace Gaia::Core::Spatial
{
    // Internal to the library.
    /// <summary>The arithmetic the library shares, its angle conversions, the round shapes' reach and the random picks.</summary>
    class MathHelpers
    {
    public:
        // Port only: the deleted constructor, which keeps the class static as C# declares it.
        MathHelpers() = delete;

        /// <summary>Multiplies an angle in degrees to give it in radians.</summary>
        static constexpr float DegreesToRadians = std::numbers::pi_v<float> / 180.0f;

        /// <summary>Multiplies an angle in radians to give it in degrees.</summary>
        static constexpr float RadiansToDegrees = 180.0f / std::numbers::pi_v<float>;

        /// <summary>How many guesses <see cref="Regions.RegionBase.TryRejectionSample" /> makes before giving up.</summary>
        /// <remarks>
        ///     A sphere fills just over half its bounding box, and a polygon or a hull usually fills more of its bounds than
        ///     that, so this many misses in a row is unlikely for any shape worth configuring. A long thin diagonal sliver is the
        ///     kind of shape that exhausts it.
        /// </remarks>
        static constexpr int MaxSampleAttempts = 32;

        /// <summary>
        ///     The square of how far a round shape reaches from its middle or its axis, its radius with its tolerance added,
        ///     for the round shapes to compare a squared distance with.
        /// </summary>
        /// <remarks>
        ///     The tolerance is the shape's own, in its own units, across the axes its distance mixes. It is added before
        ///     squaring, so that it stays a length. The radius's size is taken first, so a negative radius reaches as far as a
        ///     positive one does.
        /// </remarks>
        static float SquaredReach(float radius, float tolerance);

        /// <summary>Picks a value uniformly between two bounds.</summary>
        static float RandomInRange(Services::Random::IRandomSource& randomSource, float minInclusive, float maxExclusive);

        /// <summary>Picks a point uniformly inside a disc of the given radius around (0, 0).</summary>
        /// <remarks>
        ///     The square root keeps the density even. Without it, points would crowd toward the middle, since a ring near
        ///     the edge has far more area than a ring of the same width near the middle.
        /// </remarks>
        /// <seealso>Disk point picking, described at https://mathworld.wolfram.com/DiskPointPicking.html</seealso>
        static Vector2 RandomInDisc(Services::Random::IRandomSource& randomSource, float radius);

        /// <summary>Picks a position uniformly inside an axis-aligned box.</summary>
        static Vector3 RandomInBox(Services::Random::IRandomSource& randomSource, Vector3 min, Vector3 max);
    };
}
