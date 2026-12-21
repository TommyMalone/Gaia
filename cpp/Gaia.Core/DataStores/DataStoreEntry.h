#pragma once

#include "DataStores/DataStoreValueType.h"
#include "Strings/AiString.h"

namespace Gaia::Core::DataStores
{
    /// <summary>One name a data store holds, with the kind of value it was written as.</summary>
    class DataStoreEntry
    {
    public:
        // Port only: DataStoreEntry(), the default every C# struct has without declaring one: the Empty name and the
        // first kind, Bool.
        DataStoreEntry();

        // Internal to the library.
        /// <summary>Creates an entry for one name of a store's index of names and kinds.</summary>
        DataStoreEntry(Strings::AiString name, DataStoreValueType valueType);

        /// <summary>The name the value was written under.</summary>
        Strings::AiString GetName() const;

        /// <summary>The kind of value the name holds, which says which typed getter reads it.</summary>
        DataStoreValueType GetValueType() const;

    private:
        // Backing fields of the auto-properties above.
        Strings::AiString _name;
        DataStoreValueType _valueType;
    };
}
