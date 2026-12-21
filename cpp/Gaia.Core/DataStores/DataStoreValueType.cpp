#include "DataStores/DataStoreValueType.h"

namespace Gaia::Core::DataStores
{
    std::string_view ToString(DataStoreValueType value)
    {
        for (const Porting::EnumerationEntry<DataStoreValueType>& entry : DataStoreValueTypeNames)
        {
            if (entry.Value == value)
            {
                return entry.Name;
            }
        }

        return "";
    }
}
