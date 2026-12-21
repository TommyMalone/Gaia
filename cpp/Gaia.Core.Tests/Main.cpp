// Port only: this file has no C# twin. It is the spec program's entry point, which NUnit supplies in C#, and it
// installs the assert handler the specs that expect an exception read, and skips those specs where asserts are compiled
// out.

#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest.h>

#include <cstdlib>
#include <iostream>
#include <streambuf>
#include <vector>

#include <Porting/GaiaAssert.h>

#include "Helpers/AssertRecorder.h"

#if !GAIA_ASSERTS_ENABLED
#if !defined(__unix__) && !defined(__APPLE__)
#error "With asserts compiled out, the spec programs find the tests that expect an assert in a forked process."
#endif
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace
{
    /// <summary>A stream buffer that drops everything written to it.</summary>
    class NullStreamBuffer final : public std::streambuf
    {
    protected:
        int overflow(int character) override
        {
            return traits_type::not_eof(character);
        }
    };

#if !GAIA_ASSERTS_ENABLED
    /// <summary>
    ///     With asserts compiled out, marks the tests that expect an assert as ones doctest skips, since none can see
    ///     its assert. A forked copy of the program runs the tests with nothing printed, and hands back the tests that
    ///     read the assert recorder for an assert. The copy runs them, not the program, so that the run that reports
    ///     starts from the state the program starts in, process-wide state such as the string table included.
    /// </summary>
    /// <returns>How many tests are skipped, or -1 where the copy could not be made.</returns>
    int SkipTestsExpectingAnAssert(int argc, char** argv)
    {
        int pipeEnds[2];

        if (pipe(pipeEnds) != 0)
        {
            return -1;
        }

        pid_t child = fork();

        if (child < 0)
        {
            close(pipeEnds[0]);
            close(pipeEnds[1]);
            return -1;
        }

        if (child == 0)
        {
            close(pipeEnds[0]);

            {
                doctest::Context findingContext;
                findingContext.applyCommandLine(argc, argv);
                findingContext.setOption("quiet", true);
                findingContext.run();
            }

            // The copy shares the program's addresses, so a test's address names the same test in the parent.
            for (const doctest::TestCaseData* test :
                 Gaia::Core::Tests::Helpers::AssertRecorder::GetTestsExpectingAnAssert())
            {
                if (write(pipeEnds[1], &test, sizeof(test)) != static_cast<ssize_t>(sizeof(test)))
                {
                    std::_Exit(EXIT_FAILURE);
                }
            }

            close(pipeEnds[1]);
            std::_Exit(EXIT_SUCCESS);
        }

        close(pipeEnds[1]);

        std::vector<const doctest::TestCaseData*> testsExpectingAnAssert;
        const doctest::TestCaseData* test = nullptr;

        while (read(pipeEnds[0], &test, sizeof(test)) == static_cast<ssize_t>(sizeof(test)))
        {
            testsExpectingAnAssert.push_back(test);
        }

        close(pipeEnds[0]);

        int childStatus = 0;

        if (waitpid(child, &childStatus, 0) != child || !WIFEXITED(childStatus) ||
            WEXITSTATUS(childStatus) != EXIT_SUCCESS)
        {
            return -1;
        }

        for (const doctest::TestCaseData* testExpectingAnAssert : testsExpectingAnAssert)
        {
            // The test is an element of doctest's set of registered tests, which hands it out as const; whether it is
            // skipped plays no part in the set's order.
            const_cast<doctest::TestCaseData*>(testExpectingAnAssert)->m_skip = true;
        }

        return static_cast<int>(testsExpectingAnAssert.size());
    }
#endif
}

int main(int argc, char** argv)
{
    Gaia::Core::Tests::Helpers::AssertRecorder::Install();

    // A TraceLogSink writes to std::clog, and the C# one writes to Trace, which a test run sends nowhere a reader sees.
    // The spec program drops what reaches std::clog the same way; LogSinkSpec swaps in a buffer of its own to read it.
    NullStreamBuffer nullBuffer;
    std::streambuf* previousBuffer = std::clog.rdbuf(&nullBuffer);

#if !GAIA_ASSERTS_ENABLED
    int skippedCount = SkipTestsExpectingAnAssert(argc, argv);

    if (skippedCount < 0)
    {
        std::cerr << "The spec program could not find the tests that expect an assert." << std::endl;
        std::clog.rdbuf(previousBuffer);
        return EXIT_FAILURE;
    }
#endif

    doctest::Context context;
    context.applyCommandLine(argc, argv);

    int result = context.run();

#if !GAIA_ASSERTS_ENABLED
    std::cout << "Tests that expect an assert, skipped since asserts are compiled out: " << skippedCount
              << std::endl;
#endif

    std::clog.rdbuf(previousBuffer);
    return result;
}
