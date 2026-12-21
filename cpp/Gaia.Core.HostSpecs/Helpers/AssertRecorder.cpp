// Port only: this file has no C# twin. See AssertRecorder.h.

#include "Helpers/AssertRecorder.h"

#include <string_view>

#include <Porting/GaiaAssert.h>

namespace Gaia::Core::HostSpecs::Helpers
{
    namespace
    {
        int Count = 0;

        std::string& LastMessage()
        {
            static std::string lastMessage;

            return lastMessage;
        }

        std::set<const doctest::TestCaseData*>& TestsExpectingAnAssert()
        {
            static std::set<const doctest::TestCaseData*> testsExpectingAnAssert;

            return testsExpectingAnAssert;
        }

        /// <summary>Marks the running test, if there is one, as one that expects an assert.</summary>
        void MarkRunningTest()
        {
            const doctest::TestCaseData* runningTest = doctest::getContextOptions()->currentTest;

            if (runningTest != nullptr)
            {
                TestsExpectingAnAssert().insert(runningTest);
            }
        }

        void RecordAssert([[maybe_unused]] std::string_view condition, std::string_view message,
                          [[maybe_unused]] std::string_view file, [[maybe_unused]] int line)
        {
            Count++;
            LastMessage() = std::string(message);
        }
    }

    void AssertRecorder::Install()
    {
        Porting::SetAssertHandler(&RecordAssert);
    }

    int AssertRecorder::GetCount()
    {
        MarkRunningTest();
        return Count;
    }

    int AssertRecorder::GetCountExpectingNone()
    {
        return Count;
    }

    const std::string& AssertRecorder::GetLastMessage()
    {
        MarkRunningTest();
        return LastMessage();
    }

    const std::set<const doctest::TestCaseData*>& AssertRecorder::GetTestsExpectingAnAssert()
    {
        return TestsExpectingAnAssert();
    }
}
