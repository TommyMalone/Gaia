// Port only: this file has no C# twin. See GaiaAssert.h.

#include "Porting/GaiaAssert.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>

namespace Gaia::Core::Porting
{
    namespace
    {
        /// <summary>Writes the failure to the standard error stream and aborts, as an unhandled exception would end the run.</summary>
        void DefaultAssertHandler(std::string_view condition, std::string_view message, std::string_view file, int line)
        {
            std::fprintf(stderr, "%.*s(%d): GAIA_ASSERT(%.*s) failed: %.*s\n", static_cast<int>(file.size()),
                         file.data(), line, static_cast<int>(condition.size()), condition.data(),
                         static_cast<int>(message.size()), message.data());
            std::abort();
        }

        std::atomic<AssertHandler> Handler{&DefaultAssertHandler};
    }

    AssertHandler SetAssertHandler(AssertHandler handler)
    {
        return Handler.exchange(handler == nullptr ? &DefaultAssertHandler : handler);
    }

    void FailAssert(std::string_view condition, std::string_view message, std::string_view file, int line)
    {
        Handler.load()(condition, message, file, line);
    }
}
