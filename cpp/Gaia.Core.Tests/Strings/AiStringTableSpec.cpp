#include <algorithm>
#include <string>

#include <doctest.h>

#include <Services/Log/ILogSink.h>
#include <Strings/AiStringTable.h>

#include "Helpers/RecordingLogSink.h"

namespace Gaia::Core::Tests::Strings
{
    using namespace Gaia::Core::Strings;
    using Gaia::Core::Services::Log::ILogSink;
    using Gaia::Core::Tests::Helpers::RecordingLogSink;

    /// <summary>Covers <see cref="AiStringTable" /> reporting a hash collision, the failure that aliases two names.</summary>
    /// <remarks>
    ///     The table is process wide, so the spec swaps its sink in and restores the standing one afterward. The first of
    ///     the two colliding strings stays in the table for the rest of the run, and no other string the suite makes shares
    ///     its hash.
    /// </remarks>
    TEST_SUITE("AiStringTableSpec")
    {
        TEST_CASE("ReportsACollisionThroughItsSinkInEveryBuild")
        {
            // AiStringTable.ComputeHash is djb2, which is linear over its characters, so a two-character collision can be
            // written down directly. With lower-cased characters a1, a2 the hash is 5381 * 1089 + 33 * a1 + a2, and 33 * 98
            // + 97 equals 33 * 97 + 130, so "ba" collides with "a" followed by the character 130.
            RecordingLogSink logSink;
            ILogSink& standingSink = AiStringTable::GetLogSink();
            AiStringTable::SetLogSink(logSink);

            // Port: the C# try block. Nothing in it throws, so the block below runs after it as the finally would.
            {
                AiString first = "ba";
                AiString collider = "a\xC2\x82";

                CHECK_MESSAGE((first == collider) == true, "the two texts share a hash");
                CHECK(std::any_of(logSink.GetEntries().begin(), logSink.GetEntries().end(),
                                  [](const std::string& entry)
                                  { return entry.find("hash to the same value") != std::string::npos; }));
            }
            // Port: the C# finally block.
            {
                AiStringTable::SetLogSink(standingSink);
            }
        }

        TEST_CASE("CountsEachTextOnce")
        {
            // The table is never emptied between tests, so the count is read as a difference, across two casings of a text
            // no other test makes.
            int countBefore = AiStringTable::GetCount();

            AiString first = "CountedOnceByTheTable";
            int countAfterTheFirst = AiStringTable::GetCount();
            AiString second = "COUNTEDONCEBYTHETABLE";
            int countAfterTheSecond = AiStringTable::GetCount();

            CHECK_MESSAGE((first == second) == true, "the two casings are one name");
            CHECK_MESSAGE(countAfterTheFirst == countBefore + 1, "the first casing adds the text");
            CHECK_MESSAGE(countAfterTheSecond == countAfterTheFirst, "the second adds nothing");
        }
    }
}
