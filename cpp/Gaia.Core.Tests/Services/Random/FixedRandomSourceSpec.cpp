#include <doctest.h>

#include <Services/Random/FixedRandomSource.h>

#include "Helpers/AssertRecorder.h"

namespace Gaia::Core::Tests::Services::Random
{
    using namespace Gaia::Core::Services::Random;

    /// <summary>Covers <see cref="FixedRandomSource" />.</summary>
    /// <remarks>
    ///     Specs normally configure the value in [0, 1), the range <see cref="IRandomSource.NextFloat" /> promises,
    ///     though the tests here also use whole numbers to reach the integer overloads. What matters for the specs that use
    ///     this source is that every overload truncates and clamps into the bounds it was given, so that a reasoner or weight
    ///     function under test never reads outside a range it asked for.
    /// </remarks>
    class FixedRandomSourceSpec
    {
    public:
        FixedRandomSourceSpec() : _randomSource(ConfiguredValue), _wholeNumberSource(WholeNumberValue)
        {
            BuildRandomSource();
        }

        void BuildRandomSource()
        {
            _randomSource = FixedRandomSource(ConfiguredValue);
            _wholeNumberSource = FixedRandomSource(WholeNumberValue);
        }

    protected:
        static constexpr float ConfiguredValue = 0.75f;
        static constexpr float WholeNumberValue = 3.0f;

        FixedRandomSource _randomSource;
        FixedRandomSource _wholeNumberSource;
    };

    TEST_SUITE("FixedRandomSourceSpec")
    {
        TEST_CASE_FIXTURE(FixedRandomSourceSpec, "ReportsItsConfiguredValueAsAFloat")
        {
            CHECK(_randomSource.NextFloat() == ConfiguredValue);
        }

        TEST_CASE_FIXTURE(FixedRandomSourceSpec, "ReportsItsConfiguredValueTruncatedAsAnInt")
        {
            CHECK(_randomSource.NextInt() == 0);
            CHECK(_wholeNumberSource.NextInt() == 3);
        }

        TEST_CASE_FIXTURE(FixedRandomSourceSpec, "ClampsIntoTheRangeItIsGiven")
        {
            CHECK(_wholeNumberSource.NextInt(2) == 1);
            CHECK(_wholeNumberSource.NextInt(10) == 3);
            CHECK(_wholeNumberSource.NextInt(5, 10) == 5);
            CHECK(_wholeNumberSource.NextInt(-10, -5) == -6);
        }

        TEST_CASE_FIXTURE(FixedRandomSourceSpec, "ReportsTheBoundWhenTheRangeIsEmpty")
        {
            CHECK(_randomSource.NextInt(0) == 0);
            CHECK(_randomSource.NextInt(7, 7) == 7);
        }

        TEST_CASE_FIXTURE(FixedRandomSourceSpec, "RejectsARangeWhoseLowerBoundIsAboveItsUpperBound")
        {
            CHECK_ASSERTS(_randomSource.NextInt(5, 4));
        }
    }
}
