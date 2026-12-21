#include <unordered_map>

#include <doctest.h>

#include <Strings/AiString.h>

namespace Gaia::Core::Tests::Strings
{
    using namespace Gaia::Core::Strings;

    /// <summary>Covers <see cref="AiString" />, what a default one is and the hash a text reduces to.</summary>
    TEST_SUITE("AiStringSpec")
    {
        TEST_CASE("TreatsADefaultAsTheEmptyString")
        {
            AiString neverAssigned{};
            std::unordered_map<AiString, int> keyedByEmpty{{AiString::Empty, 1}};

            CHECK(neverAssigned.IsEmpty() == true);
            CHECK((neverAssigned == AiString::Empty) == true);
            CHECK(neverAssigned.Equals(AiString::Empty) == true);
            CHECK(neverAssigned.GetHash() == 5381ULL);
            CHECK(neverAssigned.GetText() == std::string());
            CHECK(keyedByEmpty.contains(neverAssigned) == true);
        }

        TEST_CASE("KeepsTheHashItsTextReducesTo")
        {
            // djb2 starts at 5381 and multiplies by 33 and adds each lower-cased character, so "Ab" reduces to
            // (5381 * 33 + 97) * 33 + 98.
            AiString mixedCase("Ab");

            CHECK(mixedCase.GetHash() == 5863208ULL);
            CHECK(AiString::Empty.GetHash() == 5381ULL);
        }

        // Skipped: EqualsTheSameTextArrivingBoxed, which covers only Equals(object), and C++ has no common object type
        // to box a value into.
    }
}
