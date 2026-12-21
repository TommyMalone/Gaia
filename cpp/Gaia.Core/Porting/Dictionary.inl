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

    template <typename TMap, typename TKey, typename TValue>
        requires std::same_as<typename TMap::mapped_type, TValue>
    inline bool TryGetValue(const TMap& map, const TKey& key, const TValue*& value)
    {
        auto found = map.find(key);

        if (found == map.end())
        {
            value = nullptr;
            return false;
        }

        value = &found->second;
        return true;
    }
}
