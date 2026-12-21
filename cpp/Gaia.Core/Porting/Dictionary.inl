#include "Porting/Dictionary.h"

namespace Gaia::Core::Porting
{
    template <typename TMap, typename TKey, typename TValue>
    inline bool TryGetValue(const TMap& map, const TKey& key, TValue& value)
    {
        auto found = map.find(key);

        if (found == map.end())
        {
            value = TValue{};
            return false;
        }

        value = found->second;
        return true;
    }
}
