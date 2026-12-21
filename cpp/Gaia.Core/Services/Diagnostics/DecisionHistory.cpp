#include "Services/Diagnostics/DecisionHistory.h"

#include <cstddef>

#include "Porting/GaiaAssert.h"
#include "Porting/Invariant.h"

namespace Gaia::Core::Services::Diagnostics
{
    using Strings::AiString;

    DecisionHistory::DecisionHistory(int cycleCapacity, int optionCapacity)
    {
        if (cycleCapacity < 1)
        {
            GAIA_ASSERT(cycleCapacity >= 1,
                        "a history holds at least one cycle (Parameter 'cycleCapacity')\nActual value was " +
                            Porting::FormatInvariant(cycleCapacity) + ".");
            // Port only: the safe value once the assert is compiled out, a capacity of 1, which C# never keeps because
            // it throws.
            cycleCapacity = 1;
        }

        if (optionCapacity < 1)
        {
            GAIA_ASSERT(optionCapacity >= 1,
                        "a recorded cycle holds at least one option (Parameter 'optionCapacity')\nActual value was " +
                            Porting::FormatInvariant(optionCapacity) + ".");
            // Port only: the safe value once the assert is compiled out, a capacity of 1, which C# never keeps because
            // it throws.
            optionCapacity = 1;
        }

        _cycleCapacity = cycleCapacity;
        _optionCapacity = optionCapacity;

        _cycles = std::vector<DecisionCycle>(static_cast<std::size_t>(cycleCapacity));
        _records = std::vector<DecisionRecord>(static_cast<std::size_t>(cycleCapacity) *
                                               static_cast<std::size_t>(optionCapacity));
    }

    int DecisionHistory::GetCycleCapacity() const
    {
        return _cycleCapacity;
    }

    int DecisionHistory::GetOptionCapacity() const
    {
        return _optionCapacity;
    }

    int DecisionHistory::GetCycleCount() const
    {
        return _cycleCount;
    }

    void DecisionHistory::SetCycleCount(int value)
    {
        _cycleCount = value;
    }

    DecisionCycle DecisionHistory::GetCycleFromNewest(int cyclesBack) const
    {
        if (cyclesBack < 0 || cyclesBack >= GetCycleCount())
        {
            GAIA_ASSERT(cyclesBack >= 0 && cyclesBack < GetCycleCount(),
                        "a count of cycles back from the newest is at least 0 and below the " +
                            Porting::FormatInvariant(GetCycleCount()) +
                            " cycles recorded (Parameter 'cyclesBack')\nActual value was " +
                            Porting::FormatInvariant(cyclesBack) + ".");
            // Port only: the safe value once the assert is compiled out, an empty cycle, which C# never returns because
            // it throws.
            return DecisionCycle();
        }

        return _cycles[static_cast<std::size_t>(CycleSlot(cyclesBack))];
    }

    DecisionRecord DecisionHistory::GetRecordFromNewest(int cyclesBack, int optionIndex) const
    {
        DecisionCycle cycle = GetCycleFromNewest(cyclesBack);

        // Port only: C# leaves at the exception GetCycleFromNewest throws. The C++ returns an empty record once that
        // assert has been called, rather than assert again about an option index in a cycle it could not read.
        if (cyclesBack < 0 || cyclesBack >= GetCycleCount())
        {
            return DecisionRecord();
        }

        if (optionIndex < 0 || optionIndex >= cycle.GetRecordCount())
        {
            GAIA_ASSERT(optionIndex >= 0 && optionIndex < cycle.GetRecordCount(),
                        "an option index is at least 0 and below the " +
                            Porting::FormatInvariant(cycle.GetRecordCount()) +
                            " records the cycle holds (Parameter 'optionIndex')\nActual value was " +
                            Porting::FormatInvariant(optionIndex) + ".");
            // Port only: the safe value once the assert is compiled out, an empty record, which C# never returns
            // because it throws.
            return DecisionRecord();
        }

        return _records[static_cast<std::size_t>(CycleSlot(cyclesBack) * GetOptionCapacity() + optionIndex)];
    }

    void DecisionHistory::BeginCycle(long long cycleIndex)
    {
        _newestCycle = (_newestCycle + 1) % GetCycleCapacity();
        _recordsInOpenCycle = 0;

        if (GetCycleCount() < GetCycleCapacity())
        {
            SetCycleCount(GetCycleCount() + 1);
        }

        _cycles[static_cast<std::size_t>(_newestCycle)] = DecisionCycle(cycleIndex, 0.0f, AiString::Empty, 0);
    }

    void DecisionHistory::Record(const DecisionRecord& record)
    {
        if (_recordsInOpenCycle >= GetOptionCapacity())
        {
            return;
        }

        // Port only: before the first BeginCycle the C# indexes the array at a negative slot and throws an
        // IndexOutOfRangeException. The C++ asserts with its message and records nothing.
        if (_newestCycle < 0)
        {
            GAIA_ASSERT(_newestCycle >= 0, "Index was outside the bounds of the array.");
            return;
        }

        _records[static_cast<std::size_t>(_newestCycle * GetOptionCapacity() + _recordsInOpenCycle)] = record;
        _recordsInOpenCycle++;
    }

    void DecisionHistory::EndCycle(float roll, AiString selectedName)
    {
        // Port only: before the first BeginCycle the C# indexes the array at -1 and throws an
        // IndexOutOfRangeException. The C++ asserts with its message and closes nothing.
        if (_newestCycle < 0)
        {
            GAIA_ASSERT(_newestCycle >= 0, "Index was outside the bounds of the array.");
            return;
        }

        DecisionCycle open = _cycles[static_cast<std::size_t>(_newestCycle)];

        _cycles[static_cast<std::size_t>(_newestCycle)] =
            DecisionCycle(open.GetCycleIndex(), roll, selectedName, _recordsInOpenCycle);
    }

    int DecisionHistory::CycleSlot(int cyclesBack) const
    {
        return (_newestCycle - cyclesBack + GetCycleCapacity()) % GetCycleCapacity();
    }
}
