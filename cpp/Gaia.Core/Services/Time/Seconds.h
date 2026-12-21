#pragma once

#include <string>

namespace Gaia::Core::Services::Time
{
    /// <summary>A length of time in seconds, or a moment measured as the time since the clock started.</summary>
    /// <remarks>
    ///     <para>
    ///         There is no implicit conversion from a number, so a bare number cannot stand in for a duration. Arithmetic
    ///         and comparisons stay on the type, so two times can be compared or taken apart without ever leaving it.
    ///     </para>
    ///     <para>
    ///         The backing value is a double because absolute session time outgrows a float. A float that accumulates
    ///         sixtieths of a second runs several percent off from around four and a half hours into a session. From around
    ///         seventy-seven hours it runs almost twice as fast as the time added to it, and from around a hundred and sixteen
    ///         hours it stops advancing, because the step falls below half the gap between adjacent float values. A double
    ///         holds tick precision for any session a game can run.
    ///     </para>
    /// </remarks>
    // Port: IEquatable<Seconds>, which C++ has no interface for. Equals(Seconds) and the operators are ported.
    class Seconds
    {
    public:
        /// <summary>The number of seconds.</summary>
        double GetValue() const;

        // Port only: Seconds(), the default every C# struct has without declaring one, which is no time at all.
        Seconds();

        /// <summary>Creates a time of the given number of seconds.</summary>
        explicit Seconds(double value);

        /// <summary>No time at all.</summary>
        static const Seconds Zero;

        friend Seconds operator+(Seconds left, Seconds right);

        friend Seconds operator-(Seconds left, Seconds right);

        friend bool operator<(Seconds left, Seconds right);

        friend bool operator>(Seconds left, Seconds right);

        friend bool operator<=(Seconds left, Seconds right);

        friend bool operator>=(Seconds left, Seconds right);

        bool Equals(Seconds other) const;

        // Not in C++: Equals(object), C++ has no common object type to compare against, so only Equals(Seconds) is
        // ported.

        int GetHashCode() const;

        friend bool operator==(Seconds left, Seconds right);

        friend bool operator!=(Seconds left, Seconds right);

        std::string ToString() const;

    private:
        // Backing field of the auto-property above.
        double _value;
    };
}
