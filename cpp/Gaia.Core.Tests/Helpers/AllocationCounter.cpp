// Port only: this file has no C# twin. See AllocationCounter.h.

#include "Helpers/AllocationCounter.h"

#include <cstdlib>
#include <new>

namespace
{
    thread_local std::size_t AllocationCount = 0;
    thread_local std::size_t AllocatedBytes = 0;

    void* CountedAllocate(std::size_t size)
    {
        AllocationCount++;
        AllocatedBytes += size;

        void* memory = std::malloc(size == 0 ? 1 : size);

        if (memory == nullptr)
        {
            throw std::bad_alloc();
        }

        return memory;
    }
}

void* operator new(std::size_t size)
{
    return CountedAllocate(size);
}

void* operator new[](std::size_t size)
{
    return CountedAllocate(size);
}

void operator delete(void* memory) noexcept
{
    std::free(memory);
}

void operator delete[](void* memory) noexcept
{
    std::free(memory);
}

void operator delete(void* memory, [[maybe_unused]] std::size_t size) noexcept
{
    std::free(memory);
}

void operator delete[](void* memory, [[maybe_unused]] std::size_t size) noexcept
{
    std::free(memory);
}

namespace Gaia::Core::Tests::Helpers
{
    std::size_t AllocationCounter::GetAllocationCount()
    {
        return AllocationCount;
    }

    std::size_t AllocationCounter::GetAllocatedBytes()
    {
        return AllocatedBytes;
    }
}
