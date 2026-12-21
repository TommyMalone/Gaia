#pragma once

#include "Services/Random/IRandomSource.h"

namespace Gaia::Core::Services::Random
{
    /// <summary>
    ///     A random source that always returns the same value, so a <see cref="Reasoners.DualUtilityReasoner" />
    ///     selection or any other roll is deterministic.
    /// </summary>
    class FixedRandomSource final : public IRandomSource
    {
    private:
        float _value;

    public:
        /// <summary>Creates a source that always returns 0.</summary>
        FixedRandomSource();

        /// <summary>Creates a source whose NextFloat always returns the given value.</summary>
        /// <param name="value">
        ///     The value NextFloat returns. Should be in the range [0, 1), the range
        ///     <see cref="IRandomSource.NextFloat" /> promises. The bounded NextInt overloads return it truncated to an int and
        ///     clamped into their range, and the parameterless NextInt returns it truncated, so a value in [0, 1) makes every one
        ///     of them return 0 clamped into its range.
        /// </param>
        explicit FixedRandomSource(float value);

        /// <inheritdoc />
        float NextFloat() override;

        /// <inheritdoc />
        int NextInt() override;

        /// <inheritdoc />
        int NextInt(int maxExclusive) override;

        /// <inheritdoc />
        int NextInt(int minInclusive, int maxExclusive) override;
    };
}
