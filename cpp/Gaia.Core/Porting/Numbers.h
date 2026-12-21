#pragma once

// Port only: this file has no C# twin. It writes out what float and double give a C# value type for nothing: Equals,
// which unlike == counts NaN equal to NaN, and GetHashCode; plus the (int) of a float as SaturatingToInt,
// HashCode.Combine, and MathF.Max and MathF.Min.

namespace Gaia::Core::Porting
{
    /// <summary>float.Equals: true when the two are ==, or when both are NaN.</summary>
    bool Equals(float left, float right);

    /// <summary>double.Equals: true when the two are ==, or when both are NaN.</summary>
    bool Equals(double left, double right);

    /// <summary>float.GetHashCode: the bits of the value, with every NaN hashing alike and 0 and -0 hashing alike.</summary>
    int GetHashCode(float value);

    /// <summary>
    ///     double.GetHashCode: the low word of the bits XOR the high word, with every NaN hashing alike and 0 and -0
    ///     hashing alike.
    /// </summary>
    int GetHashCode(double value);

    /// <summary>
    ///     (int)value as .NET 9 and later convert it: toward zero, with NaN giving 0 and a value out of range the nearer
    ///     bound.
    /// </summary>
    int SaturatingToInt(float value);

    /// <summary>
    ///     HashCode.Combine over hash codes already taken. .NET seeds its combination differently in each process, so no
    ///     particular value is promised, only that equal inputs combine alike.
    /// </summary>
    int CombineHashCodes(int first, int second);
}

namespace Gaia::Core::Porting
{
    /// <summary>
    ///     MathF.Max: the larger of the two, NaN when the first is NaN or when only the second is, and +0 over -0. Written
    ///     out because std::max returns the first argument whenever neither is less, which differs for NaN and for signed
    ///     zeros, and a rank compared through it must come out bit for bit as the C# does.
    /// </summary>
    float Max(float first, float second);

    /// <summary>
    ///     MathF.Min: the smaller of the two, NaN when the first is NaN or when only the second is, and -0 under +0. Written
    ///     out for the same reason as Max, since a group's rank compared through it must come out bit for bit as the C#
    ///     does.
    /// </summary>
    float Min(float first, float second);
}
