#include "Services/Random/FixedRandomSource.h"

#include <algorithm>
#include <string>

#include "Porting/GaiaAssert.h"
#include "Porting/Numbers.h"

namespace Gaia::Core::Services::Random
{
    FixedRandomSource::FixedRandomSource() : FixedRandomSource(0.0f)
    {
    }

    FixedRandomSource::FixedRandomSource(float value)
    {
        _value = value;
    }

    float FixedRandomSource::NextFloat()
    {
        return _value;
    }

    int FixedRandomSource::NextInt()
    {
        return Porting::SaturatingToInt(_value);
    }

    int FixedRandomSource::NextInt(int maxExclusive)
    {
        if (maxExclusive < 0)
        {
            GAIA_ASSERT(maxExclusive >= 0, "The upper bound is negative.");
            // Port only: the safe value returned once the assert is compiled out, the empty range's bound.
            return 0;
        }

        return NextInt(0, maxExclusive);
    }

    int FixedRandomSource::NextInt(int minInclusive, int maxExclusive)
    {
        if (minInclusive > maxExclusive)
        {
            GAIA_ASSERT(minInclusive <= maxExclusive, "The lower bound is above the upper bound.");
            // Port only: the safe value returned once the assert is compiled out, the lower bound.
            return minInclusive;
        }

        if (minInclusive == maxExclusive)
        {
            return minInclusive;
        }

        return std::clamp(Porting::SaturatingToInt(_value), minInclusive, maxExclusive - 1);
    }
}
