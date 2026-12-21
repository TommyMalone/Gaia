#pragma once

// Port only: this file has no C# twin. A GaiaLoader points the process-wide string table at the sink it is given, and a
// spec frees that sink when it ends, where in C# the collector keeps it alive. This puts the table's sink back, as the
// host specs' StandingStringTableSink does.

#include <Services/Log/ILogSink.h>
#include <Strings/AiStringTable.h>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>Puts back, when it goes, the sink the string table held when it was made.</summary>
    class StandingStringTableSink final
    {
    public:
        StandingStringTableSink() : _standingSink(Strings::AiStringTable::GetLogSink())
        {
        }

        StandingStringTableSink(const StandingStringTableSink&) = delete;
        StandingStringTableSink& operator=(const StandingStringTableSink&) = delete;

        ~StandingStringTableSink()
        {
            Strings::AiStringTable::SetLogSink(_standingSink);
        }

    private:
        Services::Log::ILogSink& _standingSink;
    };
}
