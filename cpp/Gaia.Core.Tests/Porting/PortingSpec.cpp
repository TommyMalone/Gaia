// Port only: this file has no C# twin. It holds the port's support files to what .NET gives, with each expected value
// read from .NET 10 itself (dotnet fsi), as the fresh read of the pilot asked.

#include <doctest.h>

#include <Porting/Invariant.h>
#include <Porting/Numbers.h>
#include <Porting/Utf16.h>
#include <Services/Time/Seconds.h>

#include <cmath>
#include <limits>
#include <string>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Porting
{
    using namespace Gaia::Core::Porting;

    namespace
    {
        /// <summary>The UTF-16 code units a Utf16Reader reads from the given bytes.</summary>
        std::vector<char16_t> ReadUtf16(std::string_view bytes)
        {
            std::vector<char16_t> units;
            Utf16Reader reader(bytes);

            while (reader.MoveNext())
            {
                units.push_back(reader.GetCurrent());
            }

            return units;
        }
    }

    TEST_SUITE("PortingSpec")
    {
        TEST_CASE("HashesEveryNaNAlikeAsDotNetDoes")
        {
            // .NET 10: float.NaN.GetHashCode() and (-float.NaN).GetHashCode() are both 2139095040, and
            // double.NaN.GetHashCode() and (-double.NaN).GetHashCode() are both 2146435072.
            float nan = std::numeric_limits<float>::quiet_NaN();
            double doubleNan = std::numeric_limits<double>::quiet_NaN();

            CHECK(GetHashCode(nan) == 2139095040);
            CHECK(GetHashCode(-nan) == 2139095040);
            CHECK(GetHashCode(doubleNan) == 2146435072);
            CHECK(GetHashCode(-doubleNan) == 2146435072);
            CHECK(GetHashCode(0.0f) == GetHashCode(-0.0f));
        }

        TEST_CASE("ConvertsAFloatToAnIntBySaturatingAsDotNetDoes")
        {
            // .NET 10: (int)float.NaN is 0 and (int)3e9f is 2147483647.
            CHECK(SaturatingToInt(std::numeric_limits<float>::quiet_NaN()) == 0);
            CHECK(SaturatingToInt(3e9f) == 2147483647);
            CHECK(SaturatingToInt(-3e9f) == (std::numeric_limits<int>::min)());
            CHECK(SaturatingToInt(-2.75f) == -2);
        }

        TEST_CASE("WritesInfinityAsTheInvariantCultureDoes")
        {
            // .NET 10: FormattableString.Invariant($"{double.PositiveInfinity}s") is "Infinitys", and
            // float.NegativeInfinity prints as "-Infinity".
            Services::Time::Seconds forever(std::numeric_limits<double>::infinity());

            CHECK(forever.ToString() == "Infinitys");
            CHECK(FormatInvariant(-std::numeric_limits<float>::infinity()) == "-Infinity");
            CHECK(FormatInvariant(std::numeric_limits<double>::quiet_NaN()) == "NaN");
        }

        TEST_CASE("ReadsEachMaximalIllFormedSubpartAsOneReplacementAsDotNetDoes")
        {
            // .NET 10: Encoding.UTF8.GetString of E2 82 41 F0 9F 98 is FFFD 0041 FFFD, and of
            // C0 80 ED A0 80 F4 90 80 80 E0 80 is eleven FFFDs.
            std::vector<char16_t> truncated = ReadUtf16("\xE2\x82\x41\xF0\x9F\x98");
            std::vector<char16_t> outOfRange = ReadUtf16("\xC0\x80\xED\xA0\x80\xF4\x90\x80\x80\xE0\x80");

            CHECK(truncated == std::vector<char16_t>{u'\xFFFD', u'A', u'\xFFFD'});
            CHECK(outOfRange == std::vector<char16_t>(11, u'\xFFFD'));
            CHECK(ReadUtf16("\xF0\x9F\x98\x80") == std::vector<char16_t>{u'\xD83D', u'\xDE00'});
        }

        TEST_CASE("TakesTheSmallerOfTwoFloatsAsDotNetDoes")
        {
            // .NET 10: MathF.Min(1, 2) is 1, MathF.Min(0, -0) and MathF.Min(-0, 0) are both -0, MathF.Min of NaN and 1
            // is NaN in either order, and MathF.Min(float.MinValue, 3) is float.MinValue.
            float nan = std::numeric_limits<float>::quiet_NaN();

            CHECK(Min(1.0f, 2.0f) == 1.0f);
            CHECK(Min(2.0f, 1.0f) == 1.0f);
            CHECK(std::signbit(Min(0.0f, -0.0f)));
            CHECK(std::signbit(Min(-0.0f, 0.0f)));
            CHECK(std::isnan(Min(nan, 1.0f)));
            CHECK(std::isnan(Min(1.0f, nan)));
            CHECK(Min(-std::numeric_limits<float>::infinity(), 1.0f) == -std::numeric_limits<float>::infinity());
            CHECK(Min((std::numeric_limits<float>::lowest)(), 3.0f) == (std::numeric_limits<float>::lowest)());
        }
    }
}
