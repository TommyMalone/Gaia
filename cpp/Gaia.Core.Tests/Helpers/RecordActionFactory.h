#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <Services/Log/ILogSink.h>
#include <Strings/AiString.h>

#include "Helpers/RecordAction.h"

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>
    ///     Builds <see cref="RecordAction" /> instances that share one log, one sink and one channel, so a spec that
    ///     builds many actions for one character passes the three once rather than on every action.
    /// </summary>
    class RecordActionFactory final
    {
    private:
        Strings::AiString _channel;
        std::vector<std::string>& _log;
        Services::Log::ILogSink& _logSink;

    public:
        // Internal to the library.
        /// <summary>Creates a factory whose actions all record into the given list and report through the given sink.</summary>
        /// <param name="log">The shared list every action's lifecycle calls are appended to.</param>
        /// <param name="logSink">The sink every action reports through.</param>
        /// <param name="channel">The character name every action's entries are filed under.</param>
        RecordActionFactory(std::vector<std::string>& log, Services::Log::ILogSink& logSink, Strings::AiString channel);

        // Internal to the library.
        /// <summary>Builds an action wired to the shared list, sink, and channel.</summary>
        /// <param name="name">The name the action records and logs under.</param>
        /// <param name="isDone">
        ///     The initial IsDone, defaulting to true the way <see cref="RecordAction" /> does. Pass false for an
        ///     action that keeps its option running until SetDone is called.
        /// </param>
        std::unique_ptr<RecordAction> Build(std::string_view name, bool isDone = true);
    };
}
