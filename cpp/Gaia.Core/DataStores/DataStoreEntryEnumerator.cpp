#include "DataStores/DataStoreEntryEnumerator.h"

namespace Gaia::Core::DataStores
{
    DataStoreEntryEnumerator::DataStoreEntryEnumerator(
        const std::unordered_map<Strings::AiString, DataStoreValueType>* index)
    {
        _hasIndex = index != nullptr;
        _index = index == nullptr ? std::unordered_map<Strings::AiString, DataStoreValueType>::const_iterator()
                                  : index->begin();
        _end = index == nullptr ? std::unordered_map<Strings::AiString, DataStoreValueType>::const_iterator()
                                : index->end();
    }

    DataStoreEntry DataStoreEntryEnumerator::GetCurrent() const
    {
        return DataStoreEntry(_index->first, _index->second);
    }

    DataStoreEntryEnumerator DataStoreEntryEnumerator::GetEnumerator() const
    {
        return *this;
    }

    bool DataStoreEntryEnumerator::MoveNext()
    {
        // A default iterator belongs to no map, so advancing it is undefined behavior. A store whose index has not
        // been allocated has _hasIndex false, and the walk ends without that call.
        if (!_hasIndex)
        {
            return false;
        }

        // Port only: the first MoveNext stays on the first entry, and each later one steps past the entry before.
        if (_isStarted)
        {
            ++_index;
        }

        _isStarted = true;

        return _index != _end;
    }
}
