#include "Services/Random/Xoshiro128RandomSource.h"

#include <chrono>
#include <limits>
#include <string>

#include "Porting/GaiaAssert.h"

namespace Gaia::Core::Services::Random
{
    namespace
    {
        // Port only: Environment.TickCount, the milliseconds of a steady clock, wrapped into an int as .NET wraps it.
        int TickCount()
        {
            auto elapsed = std::chrono::steady_clock::now().time_since_epoch();
            auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();

            return static_cast<int>(static_cast<std::uint32_t>(milliseconds));
        }

        // Port only: the seed the default constructor hands on, written out because C++ evaluates a signed int product
        // that overflows as undefined rather than wrapping it as unchecked C# does.
        int DefaultSeed(std::atomic<int>& defaultSeedCount)
        {
            // Port: the clock is read before the count moves, in the order C# evaluates the two operands. The count wraps
            // as Interlocked.Increment does, since the addition is done unsigned.
            std::uint32_t tickCount = static_cast<std::uint32_t>(TickCount());
            std::uint32_t count = static_cast<std::uint32_t>(defaultSeedCount.fetch_add(1)) + 1u;
            std::uint32_t mixedCount = count * 0x2545F491u;

            return static_cast<int>(tickCount ^ mixedCount);
        }
    }

    std::atomic<int> Xoshiro128RandomSource::_defaultSeedCount{0};

    Xoshiro128RandomSource::Xoshiro128RandomSource() : Xoshiro128RandomSource(DefaultSeed(_defaultSeedCount))
    {
    }

    Xoshiro128RandomSource::Xoshiro128RandomSource(int seed)
    {
        _seed = seed;

        // The four state words come from a splitmix64 walk over the seed, the seeding the generator's authors
        // recommend for their 64-bit generators, each of the walk's two outputs split into two words. The walk's
        // increment keeps the state from ever starting all zero, the one state the generator cannot leave. The seed
        // is cast to uint before it widens to ulong, so the widening zero-extends it. A negative seed's walk
        // therefore starts from the unsigned reading of its bits rather than from a sign-extended one, and a run
        // reported under a negative seed reproduces only through this same conversion.
        std::uint64_t seedingState = static_cast<std::uint32_t>(seed);

        std::uint64_t first = SplitMix64(seedingState);
        std::uint64_t second = SplitMix64(seedingState);

        _state0 = static_cast<std::uint32_t>(first);
        _state1 = static_cast<std::uint32_t>(first >> 32);
        _state2 = static_cast<std::uint32_t>(second);
        _state3 = static_cast<std::uint32_t>(second >> 32);
    }

    int Xoshiro128RandomSource::GetSeed() const
    {
        return _seed;
    }

    float Xoshiro128RandomSource::NextFloat()
    {
        // A float has a 24-bit mantissa, so every multiple of 1/2^24 below 1 is exactly representable. Dividing
        // the top 24 bits of a 32-bit value by 2^24 therefore yields at most 1 - 2^-24, with no rounding.
        const float precision = 1 << 24;

        return static_cast<float>(Next32() >> 8) / precision;
    }

    int Xoshiro128RandomSource::NextInt()
    {
        int result;

        // A result of int.MaxValue is redrawn, because IRandomSource.NextInt promises a value below it.
        do
        {
            result = static_cast<int>(Next32() >> 1);
        } while (result == (std::numeric_limits<int>::max)());

        return result;
    }

    int Xoshiro128RandomSource::NextInt(int maxExclusive)
    {
        if (maxExclusive < 0)
        {
            GAIA_ASSERT(maxExclusive >= 0, "The upper bound is negative.");
            // Port only: the safe value returned once the assert is compiled out, the empty range's bound.
            return 0;
        }

        return static_cast<int>(NextBounded(static_cast<std::uint32_t>(maxExclusive)));
    }

    int Xoshiro128RandomSource::NextInt(int minInclusive, int maxExclusive)
    {
        if (minInclusive > maxExclusive)
        {
            GAIA_ASSERT(minInclusive <= maxExclusive, "The lower bound is above the upper bound.");
            // Port only: the safe value returned once the assert is compiled out, the lower bound.
            return minInclusive;
        }

        return static_cast<int>(minInclusive + NextBounded(static_cast<std::uint32_t>(
                                                   static_cast<std::int64_t>(maxExclusive) - minInclusive)));
    }

    std::int64_t Xoshiro128RandomSource::NextBounded(std::uint32_t boundExclusive)
    {
        if (boundExclusive == 0)
        {
            return 0;
        }

        std::uint32_t threshold = static_cast<std::uint32_t>(0u - boundExclusive) % boundExclusive;
        std::uint32_t draw;

        do
        {
            draw = Next32();
        } while (draw < threshold);

        return draw % boundExclusive;
    }

    std::uint32_t Xoshiro128RandomSource::Next32()
    {
        std::uint32_t result = RotateLeft(_state1 * 5, 7) * 9;
        std::uint32_t shifted = _state1 << 9;

        _state2 ^= _state0;
        _state3 ^= _state1;
        _state1 ^= _state2;
        _state0 ^= _state3;
        _state2 ^= shifted;
        _state3 = RotateLeft(_state3, 11);

        return result;
    }

    int Xoshiro128RandomSource::DeriveSeed(int masterSeed, Strings::AiString name)
    {
        std::uint64_t state = static_cast<std::uint32_t>(masterSeed) ^ name.GetHash();

        return static_cast<int>(static_cast<std::uint32_t>(SplitMix64(state)));
    }

    std::uint64_t Xoshiro128RandomSource::SplitMix64(std::uint64_t& state)
    {
        std::uint64_t mixed = state += 0x9E3779B97F4A7C15ull;

        mixed = (mixed ^ (mixed >> 30)) * 0xBF58476D1CE4E5B9ull;
        mixed = (mixed ^ (mixed >> 27)) * 0x94D049BB133111EBull;

        return mixed ^ (mixed >> 31);
    }

    std::uint32_t Xoshiro128RandomSource::RotateLeft(std::uint32_t value, int count)
    {
        return (value << count) | (value >> (32 - count));
    }

    Xoshiro128RandomSource* Xoshiro128RandomSource::AsXoshiro128RandomSource()
    {
        return this;
    }
}
