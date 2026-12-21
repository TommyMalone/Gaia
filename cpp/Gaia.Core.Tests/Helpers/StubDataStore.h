#pragma once

#include <string>
#include <vector>

#include <DataStores/DataStoreBase.h>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>A concrete data store that records type mismatches for the spec to read.</summary>
    class StubDataStore final : public DataStores::DataStoreBase
    {
    private:
        std::vector<std::string> _typeMismatches;

    public:
        // Internal to the library.
        /// <summary>Every mismatch reported so far, as "Name stored requested".</summary>
        const std::vector<std::string>& GetTypeMismatches() const;

    protected:
        /// <summary>Records the mismatch for TypeMismatches to report.</summary>
        void OnTypeMismatch(
            Strings::AiString name,
            DataStores::DataStoreValueType storedValueType,
            DataStores::DataStoreValueType requestedValueType) override;
    };
}
