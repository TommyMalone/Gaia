#include "DataStores/DataStoreEntry.h"

namespace Gaia::Core::DataStores
{
    DataStoreEntry::DataStoreEntry() : _name(), _valueType()
    {
    }

    DataStoreEntry::DataStoreEntry(Strings::AiString name, DataStoreValueType valueType)
    {
        _name = name;
        _valueType = valueType;
    }

    Strings::AiString DataStoreEntry::GetName() const
    {
        return _name;
    }

    DataStoreValueType DataStoreEntry::GetValueType() const
    {
        return _valueType;
    }
}
