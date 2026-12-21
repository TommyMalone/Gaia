// Port only: this file has no C# twin. It is the spec program's entry point, which NUnit supplies in C#, and it
// installs the assert handler the specs that expect an exception read.

#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest.h>

#include <iostream>
#include <streambuf>

#include "Helpers/AssertRecorder.h"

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
}

int main(int argc, char** argv)
{
    Gaia::Core::Tests::Helpers::AssertRecorder::Install();

    // A TraceLogSink writes to std::clog, and the C# one writes to Trace, which a test run sends nowhere a reader sees.
    // The spec program drops what reaches std::clog the same way; LogSinkSpec swaps in a buffer of its own to read it.
    NullStreamBuffer nullBuffer;
    std::streambuf* previousBuffer = std::clog.rdbuf(&nullBuffer);

    doctest::Context context;
    context.applyCommandLine(argc, argv);

    int result = context.run();

    std::clog.rdbuf(previousBuffer);
    return result;
}
