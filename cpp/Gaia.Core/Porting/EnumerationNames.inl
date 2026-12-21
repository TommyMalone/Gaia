#include "Porting/EnumerationNames.h"

#include <bit>
#include <type_traits>
#include <utility>

namespace Gaia::Core::Porting
{
    namespace EnumerationNamesDetail
    {
        // The steps of ArraySortHelper<TKey, TValue> in .NET 10's System.Private.CoreLib, for a key type with the
        // default comparer, each on the part of the two lists from lo, of length count.

        /// <summary>Partitions of this size or less are sorted by insertion, as Array.IntrosortSizeThreshold says.</summary>
        inline constexpr int IntrosortSizeThreshold = 16;

        template <typename TKey, typename TItem>
        inline void Swap(std::vector<TKey>& keys, std::vector<TItem>& items, int i, int j)
        {
            std::swap(keys[static_cast<std::size_t>(i)], keys[static_cast<std::size_t>(j)]);
            std::swap(items[static_cast<std::size_t>(i)], items[static_cast<std::size_t>(j)]);
        }

        template <typename TKey, typename TItem>
        inline void SwapIfGreaterWithValues(std::vector<TKey>& keys, std::vector<TItem>& items, int i, int j)
        {
            if (keys[static_cast<std::size_t>(i)] > keys[static_cast<std::size_t>(j)])
            {
                Swap(keys, items, i, j);
            }
        }

        template <typename TKey, typename TItem>
        inline void InsertionSort(std::vector<TKey>& keys, std::vector<TItem>& items, int lo, int count)
        {
            for (int i = 0; i < count - 1; i++)
            {
                TKey t = keys[static_cast<std::size_t>(lo + i + 1)];
                TItem tValue = items[static_cast<std::size_t>(lo + i + 1)];
                int j = i;

                while (j >= 0 && t < keys[static_cast<std::size_t>(lo + j)])
                {
                    keys[static_cast<std::size_t>(lo + j + 1)] = keys[static_cast<std::size_t>(lo + j)];
                    items[static_cast<std::size_t>(lo + j + 1)] = items[static_cast<std::size_t>(lo + j)];
                    j--;
                }

                keys[static_cast<std::size_t>(lo + j + 1)] = t;
                items[static_cast<std::size_t>(lo + j + 1)] = tValue;
            }
        }

        template <typename TKey, typename TItem>
        inline void DownHeap(std::vector<TKey>& keys, std::vector<TItem>& items, int lo, int i, int n)
        {
            TKey d = keys[static_cast<std::size_t>(lo + i - 1)];
            TItem dValue = items[static_cast<std::size_t>(lo + i - 1)];

            while (i <= n >> 1)
            {
                int child = 2 * i;

                if (child < n && keys[static_cast<std::size_t>(lo + child - 1)] < keys[static_cast<std::size_t>(lo + child)])
                {
                    child++;
                }

                if (!(d < keys[static_cast<std::size_t>(lo + child - 1)]))
                {
                    break;
                }

                keys[static_cast<std::size_t>(lo + i - 1)] = keys[static_cast<std::size_t>(lo + child - 1)];
                items[static_cast<std::size_t>(lo + i - 1)] = items[static_cast<std::size_t>(lo + child - 1)];
                i = child;
            }

            keys[static_cast<std::size_t>(lo + i - 1)] = d;
            items[static_cast<std::size_t>(lo + i - 1)] = dValue;
        }

        template <typename TKey, typename TItem>
        inline void HeapSort(std::vector<TKey>& keys, std::vector<TItem>& items, int lo, int count)
        {
            int n = count;

            for (int i = n >> 1; i >= 1; i--)
            {
                DownHeap(keys, items, lo, i, n);
            }

            for (int i = n; i > 1; i--)
            {
                Swap(keys, items, lo, lo + i - 1);
                DownHeap(keys, items, lo, 1, i - 1);
            }
        }

        /// <summary>Partitions around the median of three, and returns the pivot's index counted from lo.</summary>
        template <typename TKey, typename TItem>
        inline int PickPivotAndPartition(std::vector<TKey>& keys, std::vector<TItem>& items, int lo, int count)
        {
            int hi = lo + count - 1;
            int middle = lo + ((count - 1) >> 1);

            SwapIfGreaterWithValues(keys, items, lo, middle);
            SwapIfGreaterWithValues(keys, items, lo, hi);
            SwapIfGreaterWithValues(keys, items, middle, hi);

            TKey pivot = keys[static_cast<std::size_t>(middle)];
            Swap(keys, items, middle, hi - 1);
            int left = lo;
            int right = hi - 1;

            while (left < right)
            {
                while (pivot > keys[static_cast<std::size_t>(++left)])
                {
                }

                while (pivot < keys[static_cast<std::size_t>(--right)])
                {
                }

                if (left >= right)
                {
                    break;
                }

                Swap(keys, items, left, right);
            }

            if (left != hi - 1)
            {
                Swap(keys, items, left, hi - 1);
            }

            return left - lo;
        }

        template <typename TKey, typename TItem>
        inline void IntroSort(std::vector<TKey>& keys, std::vector<TItem>& items, int lo, int count, int depthLimit)
        {
            int partitionSize = count;

            while (partitionSize > 1)
            {
                if (partitionSize <= IntrosortSizeThreshold)
                {
                    if (partitionSize == 2)
                    {
                        SwapIfGreaterWithValues(keys, items, lo, lo + 1);
                        return;
                    }

                    if (partitionSize == 3)
                    {
                        SwapIfGreaterWithValues(keys, items, lo, lo + 1);
                        SwapIfGreaterWithValues(keys, items, lo, lo + 2);
                        SwapIfGreaterWithValues(keys, items, lo + 1, lo + 2);
                        return;
                    }

                    InsertionSort(keys, items, lo, partitionSize);
                    return;
                }

                if (depthLimit == 0)
                {
                    HeapSort(keys, items, lo, partitionSize);
                    return;
                }

                depthLimit--;

                int p = PickPivotAndPartition(keys, items, lo, partitionSize);

                IntroSort(keys, items, lo + p + 1, partitionSize - (p + 1), depthLimit);
                partitionSize = p;
            }
        }

        /// <summary>The members in .NET's order, with each value read as unsigned beside them.</summary>
        template <typename TEnum, std::size_t Count>
        inline std::vector<EnumerationEntry<TEnum>> SortedEntries(const EnumerationDefinition<TEnum, Count>& definition)
        {
            using Storage = std::make_unsigned_t<std::underlying_type_t<TEnum>>;

            std::vector<Storage> values;
            std::vector<EnumerationEntry<TEnum>> entries;

            for (const EnumerationEntry<TEnum>& entry : definition.Entries)
            {
                values.push_back(static_cast<Storage>(entry.Value));
                entries.push_back(entry);
            }

            // EnumInfo sorts only values that are out of order, so members already in order keep their declared order.
            bool areSorted = true;

            for (std::size_t index = 1; index < values.size(); index++)
            {
                if (values[index - 1] > values[index])
                {
                    areSorted = false;
                }
            }

            if (!areSorted)
            {
                ArraySort(values, entries);
            }

            return entries;
        }
    }

    template <typename TKey, typename TItem>
    inline void ArraySort(std::vector<TKey>& keys, std::vector<TItem>& items)
    {
        if (keys.size() > 1)
        {
            int length = static_cast<int>(keys.size());
            int depthLimit = 2 * (static_cast<int>(std::bit_width(static_cast<unsigned int>(length))) - 1 + 1);
            EnumerationNamesDetail::IntroSort(keys, items, 0, length, depthLimit);
        }
    }

    template <typename TEnum, std::size_t Count>
    inline std::vector<std::string> GetEnumNames(const EnumerationDefinition<TEnum, Count>& definition)
    {
        std::vector<std::string> names;

        for (const EnumerationEntry<TEnum>& entry : EnumerationNamesDetail::SortedEntries(definition))
        {
            names.emplace_back(entry.Name);
        }

        return names;
    }

    template <typename TEnum, std::size_t Count>
    inline std::vector<TEnum> GetEnumValues(const EnumerationDefinition<TEnum, Count>& definition)
    {
        std::vector<TEnum> values;

        for (const EnumerationEntry<TEnum>& entry : EnumerationNamesDetail::SortedEntries(definition))
        {
            values.push_back(entry.Value);
        }

        return values;
    }
}
