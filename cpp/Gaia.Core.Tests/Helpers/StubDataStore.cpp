#include "Helpers/StubDataStore.h"

namespace Gaia::Core::Tests::Helpers
{
    const std::vector<std::string>& StubDataStore::GetTypeMismatches() const
    {
        return _typeMismatches;
    }

    void StubDataStore::OnTypeMismatch(
        Strings::AiString name,
        DataStores::DataStoreValueType storedValueType,
        DataStores::DataStoreValueType requestedValueType)
    {
        _typeMismatches.push_back(name.ToString() + " " + std::string(DataStores::ToString(storedValueType)) + " " +
                                  std::string(DataStores::ToString(requestedValueType)));
    }
}
