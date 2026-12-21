#include "Helpers/RecordActionFactory.h"

namespace Gaia::Core::Tests::Helpers
{
    RecordActionFactory::RecordActionFactory(std::vector<std::string>& log, Services::Log::ILogSink& logSink,
                                             Strings::AiString channel) :
        _channel(channel), _log(log), _logSink(logSink)
    {
    }

    std::unique_ptr<RecordAction> RecordActionFactory::Build(std::string_view name, bool isDone)
    {
        auto action = std::make_unique<RecordAction>(name, _log, isDone);
        action->SetLogSink(_logSink);
        action->SetLogChannel(_channel);

        return action;
    }
}
