#pragma once

namespace Gaia::Core::Services::Random
{
    class Xoshiro128RandomSource;

    /// <summary>Supplies the random values needed throughout Gaia. A roll is one value taken from the source.</summary>
    /// <remarks>The source is injected rather than accessed statically, so that tests can substitute a deterministic source.</remarks>
    /// <seealso>"Modular AI", Section 8.4.4.6</seealso>
    class IRandomSource
    {
    public:
        // Port only: the virtual destructor every C++ interface needs.
        virtual ~IRandomSource() = default;

        /// <summary>Produces a random floating-point value.</summary>
        /// <returns>A value at or above 0 and below 1.</returns>
        virtual float NextFloat() = 0;

        /// <summary>Produces a random non-negative integer.</summary>
        /// <returns>A value at or above 0 and below int.MaxValue.</returns>
        virtual int NextInt() = 0;

        /// <summary>Produces a random non-negative integer below the given bound.</summary>
        /// <param name="maxExclusive">
        ///     The upper bound. Must not be negative. A bound above 0 is never returned, and a bound of 0
        ///     returns 0.
        /// </param>
        /// <returns>A value at or above 0 and below maxExclusive.</returns>
        /// <exception cref="GAIA_ASSERT">maxExclusive is negative.</exception>
        virtual int NextInt(int maxExclusive) = 0;

        /// <summary>Produces a random integer within the given range.</summary>
        /// <param name="minInclusive">The lower bound, which may be returned.</param>
        /// <param name="maxExclusive">
        ///     The upper bound. Must not be below minInclusive. A bound above minInclusive is never
        ///     returned, and equal bounds return that value.
        /// </param>
        /// <returns>A value at or above minInclusive and below maxExclusive.</returns>
        /// <exception cref="GAIA_ASSERT">minInclusive is above maxExclusive.</exception>
        virtual int NextInt(int minInclusive, int maxExclusive) = 0;

        // Internal to the library.
        // Port only: the type test C# writes as randomSource is Xoshiro128RandomSource. The port has no RTTI, so this
        // answers null and Xoshiro128RandomSource overrides it to answer itself.
        virtual Xoshiro128RandomSource* AsXoshiro128RandomSource()
        {
            return nullptr;
        }
    };
}
