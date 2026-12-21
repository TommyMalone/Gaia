#include "Strings/AiStringTable.h"

#include "Porting/Dictionary.h"
#include "Porting/Utf16.h"
#include "Services/Log/ILogSink.h"
#include "Services/Log/LogSinkExtensions.h"
#include "Services/Log/TraceLogSink.h"

namespace Gaia::Core::Strings
{
    namespace
    {
        // Port only: the TraceLogSink the C# makes with new for LogSink's initial value.
        constinit Services::Log::TraceLogSink DefaultLogSink;
    }

    std::mutex AiStringTable::Lock;

    std::unordered_map<std::uint64_t, std::string>& AiStringTable::Texts()
    {
        static std::unordered_map<std::uint64_t, std::string> texts;

        return texts;
    }

    AiString AiStringTable::GaiaChannel = "Gaia";

    std::atomic<Services::Log::ILogSink*> AiStringTable::_logSink{&DefaultLogSink};

    Services::Log::ILogSink& AiStringTable::GetLogSink()
    {
        return *_logSink.load();
    }

    void AiStringTable::SetLogSink(Services::Log::ILogSink& value)
    {
        _logSink.store(&value);
    }

    int AiStringTable::GetCount()
    {
        std::lock_guard<std::mutex> lock(Lock);

        return static_cast<int>(Texts().size());
    }

    const std::string& AiStringTable::GetText(std::uint64_t hash)
    {
        // Port only: the empty string handed back for a hash not in the table, which C# writes as string.Empty.
        static const std::string emptyText;

        std::lock_guard<std::mutex> lock(Lock);

        // Port only: the local the C# declares inside the call as out string? text, pointing at the text the table
        // holds, so reading it back allocates nothing.
        const std::string* text = nullptr;

        return Porting::TryGetValue(Texts(), hash, text) ? *text : emptyText;
    }

    std::uint64_t AiStringTable::Register(std::string_view text)
    {
        std::uint64_t hash = ComputeHash(text);
        const std::string* collidingText = nullptr;

        {
            std::lock_guard<std::mutex> lock(Lock);

            // Port only: the local the C# declares inside the call as out string? registeredText, pointing at the text
            // the table holds.
            const std::string* registeredText = nullptr;

            if (Porting::TryGetValue(Texts(), hash, registeredText))
            {
                if (!Porting::EqualsOrdinalIgnoreCase(text, *registeredText))
                {
                    collidingText = registeredText;
                }
            }
            else
            {
                Texts()[hash] = std::string(text);
            }
        }

        // Reported outside the lock, since a sink is host code that must not run under it.
        if (collidingText != nullptr)
        {
            Services::Log::LogError(GetLogSink(), GaiaChannel,
                                    "the strings \"" + std::string(text) + "\" and \"" + *collidingText +
                                        "\" hash to the same value");
        }

        return hash;
    }

    std::uint64_t AiStringTable::ComputeHash(std::string_view text)
    {
        std::uint64_t hash = EmptyTextHash;

        Porting::Utf16Reader characters(text);

        while (characters.MoveNext())
        {
            char16_t character = characters.GetCurrent();
            hash = (hash << 5) + hash + Porting::ToLowerInvariant(character);
        }

        return hash;
    }
}
