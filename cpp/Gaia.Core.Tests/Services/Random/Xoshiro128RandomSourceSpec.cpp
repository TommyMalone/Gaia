#include <limits>

#include <doctest.h>

#include <Services/Random/Xoshiro128RandomSource.h>
#include <Strings/AiString.h>

#include "Helpers/AssertRecorder.h"

namespace Gaia::Core::Tests::Services::Random
{
    using namespace Gaia::Core::Services::Random;
    using Gaia::Core::Strings::AiString;

    /// <summary>Covers <see cref="Xoshiro128RandomSource" />, the seed that reproduces runs and the sequence the seed pins.</summary>
    /// <remarks>
    ///     The pinned-roll tests hold the generator to exact values, so a change to the algorithm, the seeding or the way
    ///     a roll is drawn fails here before it silently invalidates every recorded run. Each expected float is written as a
    ///     24-bit integer over 2^24, because NextFloat produces a roll by dividing the top 24 bits of a 32-bit value by 2^24.
    /// </remarks>
    class Xoshiro128RandomSourceSpec
    {
    public:
        Xoshiro128RandomSourceSpec() : _source(Seed)
        {
            BuildRandomSource();
        }

        void BuildRandomSource()
        {
            _source = Xoshiro128RandomSource(Seed);
        }

    protected:
        static constexpr int Seed = 7;
        static constexpr float Precision = 1 << 24;

        Xoshiro128RandomSource _source;
    };

    TEST_SUITE("Xoshiro128RandomSourceSpec")
    {
        TEST_CASE_FIXTURE(Xoshiro128RandomSourceSpec, "ReproducesItsSequenceFromItsSeed")
        {
            Xoshiro128RandomSource replay(_source.GetSeed());

            for (int draw = 0; draw < 5; draw++)
            {
                CHECK_MESSAGE(replay.NextFloat() == _source.NextFloat(), "the same seed produces the same sequence");
            }
        }

        TEST_CASE_FIXTURE(Xoshiro128RandomSourceSpec, "TakesASeedOfItsOwnWhenGivenNone")
        {
            Xoshiro128RandomSource source;

            float firstDraw = source.NextFloat();

            Xoshiro128RandomSource replay(source.GetSeed());

            CHECK_MESSAGE(replay.NextFloat() == firstDraw,
                          "the self-chosen seed reproduces the run the same way a given one does");
        }

        TEST_CASE_FIXTURE(Xoshiro128RandomSourceSpec, "ReproducesTheReferenceFloatsOfSeedSeven")
        {
            // These are the first three rolls of seed 7, computed from the published xoshiro128** and splitmix64
            // definitions outside this codebase. They hold on any runtime because this codebase implements the generator.
            CHECK(_source.NextFloat() == 7035534.0f / Precision);
            CHECK(_source.NextFloat() == 6071585.0f / Precision);
            CHECK(_source.NextFloat() == 11690628.0f / Precision);
        }

        TEST_CASE_FIXTURE(Xoshiro128RandomSourceSpec, "BoundsItsRollsExactly")
        {
            // The first three 32-bit values of seed 7 modulo 100, pinned the same way the floats are.
            CHECK(_source.NextInt(100) == 69);
            CHECK(_source.NextInt(100) == 24);
            CHECK(_source.NextInt(100) == 42);
            CHECK_MESSAGE(_source.NextInt(0) == 0, "a bound of 0 returns 0");
            CHECK_ASSERTS(_source.NextInt(-1));
        }

        TEST_CASE_FIXTURE(Xoshiro128RandomSourceSpec, "StaysInsideARangeThatSpansZero")
        {
            for (int draw = 0; draw < 100; draw++)
            {
                int value = _source.NextInt(-5, 5);

                CHECK((value >= -5 && value <= 4));
            }
        }

        TEST_CASE_FIXTURE(Xoshiro128RandomSourceSpec, "ReturnsTheLowerBoundForAnEmptyRange")
        {
            CHECK(_source.NextInt(5, 5) == 5);
        }

        TEST_CASE_FIXTURE(Xoshiro128RandomSourceSpec, "ReproducesTheReferenceValuesOfAKnownSeed")
        {
            // Seed 1's values, computed from the published xoshiro128**, splitmix64 and djb2 definitions outside this
            // codebase. The range from int.MinValue to 2 to the 30th spans 3 times 2 to the 30th, so its rejection
            // threshold is 2 to the 30th. Seed 1 is chosen because its first three values for that range fall below the
            // threshold and are drawn again, where seed 7 keeps its first.
            const int referenceSeed = 1;
            AiString asterName = "Aster";

            Xoshiro128RandomSource source(referenceSeed);

            CHECK(source.NextInt() == 847552733);
            CHECK(source.NextInt(10, 20) == 19);
            CHECK(source.NextInt((std::numeric_limits<int>::min)(), 1 << 30) == -1182203801);
            CHECK(Xoshiro128RandomSource::DeriveSeed(referenceSeed, asterName) == 1494917191);
        }

        TEST_CASE_FIXTURE(Xoshiro128RandomSourceSpec, "DerivesAStreamSeedFromAMasterAndAName")
        {
            AiString asterName = "Aster";

            int derived = Xoshiro128RandomSource::DeriveSeed(7, asterName);

            CHECK_MESSAGE(Xoshiro128RandomSource::DeriveSeed(7, asterName) == derived,
                          "the same master and name always meet at the same seed");
            CHECK(Xoshiro128RandomSource::DeriveSeed(8, asterName) != derived);
            CHECK(Xoshiro128RandomSource::DeriveSeed(7, AiString("Briar")) != derived);
        }

        TEST_CASE_FIXTURE(Xoshiro128RandomSourceSpec, "SeedsDefaultSourcesApartHoweverFastTheyAreMade")
        {
            // The default constructor combines the steady clock's millisecond reading with a count of default
            // constructions. Two constructions at the same reading would share a seed without the count, and correlated
            // sources are the failure a default should never quietly hand out.
            Xoshiro128RandomSource firstSource;
            Xoshiro128RandomSource secondSource;

            CHECK(firstSource.GetSeed() != secondSource.GetSeed());
        }
    }
}
