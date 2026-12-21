#pragma once

#include <numbers>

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

        // Not in the pilot: MaxSampleAttempts, used only by the regions.

        // Not in the pilot: SquaredReach, used only by the regions.

        // Not in the pilot: RandomInRange, used only by the regions and RandomInBox.

        // Not in the pilot: RandomInDisc, used only by the regions.

        // Not in the pilot: RandomInBox, used only by the regions.
    };
}
