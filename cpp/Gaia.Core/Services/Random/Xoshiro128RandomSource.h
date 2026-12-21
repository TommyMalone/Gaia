#pragma once

#include <atomic>
#include <cstdint>

#include "Services/Random/IRandomSource.h"
#include "Strings/AiString.h"

namespace Gaia::Core::Services::Random
{
    /// <summary>
    ///     The default random source, a xoshiro128** generator. Construct with a seed to reproduce a run, or without one
    ///     to take a seed from the clock.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         The generator is implemented here rather than wrapping System.Random because that class documents its
    ///         algorithm as unspecified, and a seed reported on one runtime could then produce a different sequence on
    ///         another. The same seed produces the same sequence on every runtime this class compiles for.
    ///     </para>
    ///     <para>
    ///         A reported seed reproduces a run only while every component draws in the same order, so a change that adds,
    ///         removes or reorders draws on the decision path shifts every value drawn from the same source after it.
    ///     </para>
    /// </remarks>
    /// <seealso>David Blackman and Sebastiano Vigna, xoshiro128**, described at https://prng.di.unimi.it</seealso>
    class Xoshiro128RandomSource final : public IRandomSource
    {
    private:
        /// <summary>A count of default constructions, mixed into each default seed.</summary>
        static std::atomic<int> _defaultSeedCount;

        std::uint32_t _state0;
        std::uint32_t _state1;
        std::uint32_t _state2;
        std::uint32_t _state3;

    public:
        /// <summary>Creates a source seeded from the clock.</summary>
        /// <remarks>
        ///     The steady clock's reading in milliseconds, as Environment.TickCount gives it, is combined with a count of
        ///     default constructions, because a loop that makes several default sources inside one millisecond would otherwise
        ///     hand them all the same seed and the sources would move in step. The count is multiplied by 0x2545F491 first, so
        ///     consecutive counts differ across the whole word. Clock readings a millisecond apart differ only in their low
        ///     bits, where an unmultiplied count could cancel the difference.
        /// </remarks>
        Xoshiro128RandomSource();

        /// <summary>Creates a source that runs from the given seed.</summary>
        explicit Xoshiro128RandomSource(int seed);

        /// <summary>The seed the sequence runs from, including a seed taken from the clock.</summary>
        int GetSeed() const;

        /// <inheritdoc />
        float NextFloat() override;

        /// <inheritdoc />
        int NextInt() override;

        /// <inheritdoc />
        int NextInt(int maxExclusive) override;

        /// <inheritdoc />
        int NextInt(int minInclusive, int maxExclusive) override;

    private:
        /// <summary>Produces a value at or above 0 and below the bound, exactly uniformly. A bound of 0 returns 0.</summary>
        /// <remarks>
        ///     The threshold is 2^32 mod the bound. A 32-bit value below it is rejected and redrawn, so every value below the
        ///     bound is produced by the same number of accepted 32-bit values and none is favored. The redraw count depends on the
        ///     drawn values, so how many values a bounded draw takes varies, and every draw that follows from the source depends
        ///     on it.
        /// </remarks>
        std::int64_t NextBounded(std::uint32_t boundExclusive);

        /// <summary>Advances the generator one step and produces its next 32 bits.</summary>
        std::uint32_t Next32();

    public:
        // Internal to the library.
        /// <summary>Derives a stream seed from a master seed and a name, the same pair always giving the same seed.</summary>
        /// <remarks>
        ///     One splitmix64 step over the master seed combined with the name's hash. <see cref="Factories.GaiaLoader" />
        ///     seeds a named actor's brain this way, so the brain keeps its stream when a content edit shifts the load order. Like
        ///     the generator, the mix and each name's AiString.GetHash must stay unchanged for a reported seed to reproduce a run.
        /// </remarks>
        static int DeriveSeed(int masterSeed, Strings::AiString name);

    private:
        /// <summary>
        ///     One step of the splitmix64 sequence, used to spread the seed across the state words and, in DeriveSeed, to mix
        ///     a master seed with a name.
        /// </summary>
        static std::uint64_t SplitMix64(std::uint64_t& state);

        /// <summary>Rotates the bits of the value left by the count, the bits shifted out coming back in at the bottom.</summary>
        static std::uint32_t RotateLeft(std::uint32_t value, int count);

    public:
        // Internal to the library.
        // Port only: answers this source, standing in for the type test randomSource is Xoshiro128RandomSource.
        Xoshiro128RandomSource* AsXoshiro128RandomSource() override;

    private:
        // Backing field of the auto-property above.
        int _seed;
    };
}
