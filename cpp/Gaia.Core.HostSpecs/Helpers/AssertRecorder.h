#pragma once

// Port only: this file has no C# twin. A C# host spec that expects an exception becomes a spec that expects the assert
// handler to be called, as in Gaia.Core.Tests, and this is the handler the host spec program installs to count those
// calls, through the public Porting::SetAssertHandler a game would use.

#include <string>

#include <doctest.h>

namespace Gaia::Core::HostSpecs::Helpers
{
    /// <summary>Counts the asserts the library fails, and keeps the message of the most recent one.</summary>
    class AssertRecorder
    {
    public:
        AssertRecorder() = delete;

        /// <summary>Installs the counting handler in place of the default, which aborts.</summary>
        static void Install();

        /// <summary>How many asserts have failed since the program started.</summary>
        static int GetCount();

        /// <summary>The message of the most recent failed assert.</summary>
        static const std::string& GetLastMessage();
    };
}

/// <summary>Checks that evaluating the expression fails at least one assert, as Throws checks that it throws in C#.</summary>
#define CHECK_ASSERTS(expression)                                                                                     \
    do                                                                                                                \
    {                                                                                                                 \
        int assertsBefore = ::Gaia::Core::HostSpecs::Helpers::AssertRecorder::GetCount();                            \
        static_cast<void>(expression);                                                                                \
        CHECK_MESSAGE(::Gaia::Core::HostSpecs::Helpers::AssertRecorder::GetCount() > assertsBefore,                  \
                      "expected an assert from " #expression);                                                        \
    } while (false)
