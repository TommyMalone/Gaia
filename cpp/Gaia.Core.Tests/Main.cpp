// Port only: this file has no C# twin. It is the spec program's entry point, which NUnit supplies in C#, and it
// installs the assert handler the specs that expect an exception read.

#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest.h>

#include "Helpers/AssertRecorder.h"

int main(int argc, char** argv)
{
    Gaia::Core::Tests::Helpers::AssertRecorder::Install();

    doctest::Context context;
    context.applyCommandLine(argc, argv);

    return context.run();
}
