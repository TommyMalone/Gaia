#pragma once

// Port only: this file has no C# twin. The C# measures allocation with GC.GetAllocatedBytesForCurrentThread, and the
// C++ counts the calls to a replaced global operator new instead.

#include <cstddef>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>Reads the counts the spec program's replaced global operator new keeps.</summary>
    class AllocationCounter
    {
    public:
        AllocationCounter() = delete;

        /// <summary>How many times operator new has been called on this thread since the program started.</summary>
        static std::size_t GetAllocationCount();

        /// <summary>How many bytes operator new has been asked for on this thread since the program started.</summary>
        static std::size_t GetAllocatedBytes();
    };
}
