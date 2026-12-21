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
        return Count;
    }

    const std::string& AssertRecorder::GetLastMessage()
    {
        return LastMessage();
    }
}
