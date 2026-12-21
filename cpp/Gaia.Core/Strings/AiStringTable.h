#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>

#include "Strings/AiString.h"

namespace Gaia::Core::Services::Log
{
    class ILogSink;
}

namespace Gaia::Core::Strings
{
    /// <summary>Holds the text behind every <see cref="AiString" /> that has been created.</summary>
    /// <remarks>
    ///     <para>
    ///         An <see cref="AiString" /> carries only a hash, so the original text has to live somewhere for debug output
    ///         to read it back.
    ///     </para>
    ///     <para>The table is process wide because two strings with the same text are the same string wherever they were made.</para>
    ///     <para>
    ///         Nothing is ever evicted, so the table lives as long as the process. Names built from dynamic strings, such as
    ///         an id appended to a prefix per entity, grow it without bound and do not belong in AiStrings.
    ///     </para>
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.4.1</seealso>
    class AiStringTable
    {
    public:
        // Port only: the deleted constructor, which keeps the class static as C# declares it.
        AiStringTable() = delete;

        // Internal to the library.
        /// <summary>The hash of empty text, which is the value djb2 starts from.</summary>
        static constexpr std::uint64_t EmptyTextHash = 5381;

    private:
        /// <summary>Guards Texts against a read on one thread racing a write on another.</summary>
        /// <remarks>
        ///     Register usually happens while a configuration is loading, and GetText usually happens while debug output is
        ///     being written. The two can run on different threads. A std::unordered_map tolerates concurrent reads but not a
        ///     read alongside a write. A read that overlaps a write is undefined behavior, which can miss a key that is
        ///     present, return a torn entry or crash.
        /// </remarks>
        static std::mutex Lock;

        /// <summary>The text behind every registered hash.</summary>
        // Port: a function holding the table as a local static, so it exists before AiString::Empty, a static defined in
        // another file, registers its text.
        static std::unordered_map<std::uint64_t, std::string>& Texts();

        /// <summary>The channel a collision is reported on, held so that reporting one registers nothing itself.</summary>
        static AiString GaiaChannel;

        // Port: the static constructor, which C++ folds into the definition of GaiaChannel. Texts is a local static, so it
        // exists by then.

    public:
        /// <summary>Where a hash collision is reported. Replaceable so a host routes it to its own console.</summary>
        /// <remarks>
        ///     <para>
        ///         A collision gives two unrelated names the same hash, so every lookup keyed on them treats them as one name,
        ///         and nothing afterwards can tell them apart. Without the report, it would show only in what the lookups answer,
        ///         a data store handing back the wrong variable's value or a factory building the wrong component for an element.
        ///         It is reported through this sink in every build rather than by an assert, because a collision depends on which
        ///         names exist, so two names can first collide after the game ships, when a patch or downloadable content adds
        ///         one, and a release build runs no asserts.
        ///     </para>
        ///     <para>
        ///         This is process wide, as the table is, so the sink in force is the one the most recently constructed
        ///         <see cref="Factories.GaiaLoader" /> set. A host that wants the report somewhere else sets this itself, once its
        ///         loaders are built.
        ///     </para>
        ///     <para>The game owns the sink it sets, and keeps it alive for as long as it is set here.</para>
        /// </remarks>
        static Services::Log::ILogSink& GetLogSink();

        static void SetLogSink(Services::Log::ILogSink& value);

        /// <summary>How many distinct strings have been registered.</summary>
        static int GetCount();

        /// <summary>Reports the text a hash was made from.</summary>
        /// <returns>The registered text, or an empty string if the hash is not in the table.</returns>
        static const std::string& GetText(std::uint64_t hash);

        // Internal to the library.
        /// <summary>Hashes the given text and records it, so that the text can be read back later.</summary>
        /// <remarks>
        ///     Two different texts can hash to the same value, so a hash that already belongs to other text is reported
        ///     through <see cref="GetLogSink" /> as an error. The same text in another casing is the same string, so the table
        ///     keeps the casing registered first and GetText reports that one. A name registered once and kept as a static
        ///     <see cref="AiString" /> never comes back here, and comparing two of them never touches the table, so a cycle takes
        ///     the lock only in <see cref="GetText" />, when logging reads text back.
        /// </remarks>
        static std::uint64_t Register(std::string_view text);

    private:
        /// <summary>The djb2 hash, over the lower cased text so that comparisons ignore case.</summary>
        /// <seealso>djb2, described at https://www.cse.yorku.ca/~oz/hash.html</seealso>
        static std::uint64_t ComputeHash(std::string_view text);

        // Backing field of the auto-property above.
        // Port: atomic, since C# reads and writes a reference whole, and a plain pointer read beside a write on another
        // thread is a data race in C++.
        static std::atomic<Services::Log::ILogSink*> _logSink;
    };
}
