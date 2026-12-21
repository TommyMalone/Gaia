#pragma once

#include <unordered_map>

#include "DataStores/DataStoreEntry.h"
#include "DataStores/DataStoreValueType.h"
#include "Strings/AiString.h"

namespace Gaia::Core::DataStores
{
    /// <summary>Walks the names a data store holds, one <see cref="DataStoreEntry" /> at a time.</summary>
    /// <remarks>
    ///     <para>
    ///         The enumerator is a value type, so a walk over <see cref="DataStoreBase.GetEntries" /> keeps it on the stack
    ///         and allocates nothing.
    ///     </para>
    ///     <para>
    ///         The walk reads the index of names and kinds the store is keeping rather than a copy taken when it started.
    ///         Writing a new name while it runs therefore can invalidate the walk, as it can invalidate an iterator of the
    ///         map itself, and removing the name the walk stands on always does. The next MoveNext is then undefined
    ///         behavior.
    ///     </para>
    ///     <para>Port: the walk holds iterators into the store's index, so the store outlives the walk.</para>
    /// </remarks>
    class DataStoreEntryEnumerator
    {
    private:
        /// <summary>False for a store that has never been written to, since its index is allocated on the first write.</summary>
        bool _hasIndex;

        std::unordered_map<Strings::AiString, DataStoreValueType>::const_iterator _index;

        // Port only: the end of the index, which a Dictionary enumerator knows without being told.
        std::unordered_map<Strings::AiString, DataStoreValueType>::const_iterator _end;

        // Port only: whether MoveNext has run, since a Dictionary enumerator starts before the first entry and an
        // iterator starts on it.
        bool _isStarted = false;

    public:
        // Port only: DataStoreEntryEnumerator(), the default every C# struct has without declaring one, which walks
        // nothing.
        DataStoreEntryEnumerator();

        // Internal to the library.
        /// <summary>Creates an enumerator over a store's index of names and kinds, or over nothing when it has none.</summary>
        explicit DataStoreEntryEnumerator(const std::unordered_map<Strings::AiString, DataStoreValueType>* index);

        /// <summary>The entry the walk has reached.</summary>
        DataStoreEntry GetCurrent() const;

        /// <summary>Hands back this enumerator, which is what a foreach statement asks a collection for in C#.</summary>
        DataStoreEntryEnumerator GetEnumerator() const;

        /// <summary>Moves the walk to the next entry.</summary>
        /// <returns>True while an entry is left to read.</returns>
        bool MoveNext();
    };
}
