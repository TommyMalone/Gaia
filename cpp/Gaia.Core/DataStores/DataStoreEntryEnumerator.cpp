#include "DataStores/DataStoreEntryEnumerator.h"

namespace Gaia::Core::DataStores
{
    DataStoreEntryEnumerator::DataStoreEntryEnumerator() : DataStoreEntryEnumerator(nullptr)
    {
    }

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
        // Port only: a Dictionary enumerator reads the default pair before the first MoveNext, after the last and
        // when it walks nothing. An iterator has nothing to read there, so the default entry is made here.
        if (!_hasIndex || !_isStarted || _index == _end)
        {
            return DataStoreEntry();
        }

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

        // Port only: the first MoveNext stays on the first entry, and each later one steps past the entry before. A
        // walk that has ended stays ended, as a Dictionary enumerator does, since stepping past the end is undefined.
        if (_isStarted)
        {
            if (_index == _end)
            {
                return false;
            }

            ++_index;
        }

        _isStarted = true;

        return _index != _end;
    }
}
