#pragma once

// Port only: this file has no C# twin. A C# spec that expects an exception becomes a spec that expects the assert
// handler to be called, and this is the handler the spec program installs to count those calls.

#include <set>
#include <string>

#include <doctest.h>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>Counts the asserts the library fails, and keeps the message of the most recent one.</summary>
    class AssertRecorder
    {
    public:
        AssertRecorder() = delete;

        /// <summary>Installs the counting handler in place of the default, which aborts.</summary>
        static void Install();

        /// <summary>
        ///     How many asserts have failed since the program started. Reading it marks the running test as one that
        ///     expects an assert.
        /// </summary>
        static int GetCount();

        /// <summary>How many asserts have failed since the program started, without marking the running test.</summary>
        static int GetCountExpectingNone();

        /// <summary>
        ///     The message of the most recent failed assert. Reading it marks the running test as one that expects an
        ///     assert.
        /// </summary>
        static const std::string& GetLastMessage();

        /// <summary>
        ///     The tests that have read the recorder for an assert, through GetCount or GetLastMessage, which a build with
        ///     asserts compiled out skips.
        /// </summary>
        static const std::set<const doctest::TestCaseData*>& GetTestsExpectingAnAssert();
    };
}

/// <summary>Checks that evaluating the expression fails at least one assert, as Throws checks that it throws in C#.</summary>
#define CHECK_ASSERTS(expression)                                                                                     \
    do                                                                                                                \
    {                                                                                                                 \
        int assertsBefore = ::Gaia::Core::Tests::Helpers::AssertRecorder::GetCount();                                \
        static_cast<void>(expression);                                                                                \
        CHECK_MESSAGE(::Gaia::Core::Tests::Helpers::AssertRecorder::GetCount() > assertsBefore,                      \
                      "expected an assert from " #expression);                                                        \
    } while (false)

/// <summary>Checks that evaluating the expression fails no assert, as Throws.Nothing checks that it throws nothing.</summary>
#define CHECK_NO_ASSERTS(expression)                                                                                  \
    do                                                                                                                \
    {                                                                                                                 \
        int assertsBefore = ::Gaia::Core::Tests::Helpers::AssertRecorder::GetCountExpectingNone();                    \
        static_cast<void>(expression);                                                                                \
        CHECK_MESSAGE(::Gaia::Core::Tests::Helpers::AssertRecorder::GetCountExpectingNone() == assertsBefore,        \
                      "expected no assert from " #expression);                                                        \
    } while (false)
