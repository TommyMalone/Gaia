#include "Helpers/OwnedList.h"

namespace Gaia::Core::Tests::Helpers
{
    template <typename TBase, typename... TItems>
    inline std::vector<std::unique_ptr<TBase>> MakeOwnedList(std::unique_ptr<TItems>... items)
    {
        std::vector<std::unique_ptr<TBase>> list;
        list.reserve(sizeof...(items));
        (list.push_back(std::move(items)), ...);

        return list;
    }
}

namespace Gaia::Core::Tests::Helpers
{
    template <typename TBase>
    inline std::vector<TBase*> GetPointers(const std::vector<std::unique_ptr<TBase>>& list)
    {
        std::vector<TBase*> pointers;
        pointers.reserve(list.size());

        for (const std::unique_ptr<TBase>& item : list)
        {
            pointers.push_back(item.get());
        }

        return pointers;
    }
}
