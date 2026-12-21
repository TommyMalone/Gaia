#include <doctest.h>

#include <Helpers/AllocationCounter.h>
#include <Helpers/AssertRecorder.h>
#include <Helpers/SpecSupport.h>
#include <Services/Diagnostics/DecisionCycle.h>
#include <Services/Diagnostics/DecisionHistory.h>
#include <Services/Diagnostics/DecisionRecord.h>
#include <Strings/AiString.h>

#include <cstddef>
#include <string>

namespace Gaia::Core::Tests::Services::Diagnostics
{
    using namespace Gaia::Core::Services::Diagnostics;
    using Gaia::Core::Strings::AiString;
    using Helpers::AllocationCounter;
    using Helpers::AssertRecorder;

    /// <summary>Covers <see cref="DecisionHistory" />, the ring it keeps and the cycles it reads back from the newest.</summary>
    /// <remarks>
    ///     Cycles are written through the internal recording surface the monitor uses, with small capacities so the
    ///     wrap-around cases stay readable. What a recorded cycle means is covered where it is recorded, in
    ///     <see cref="Reasoners.DualUtilityReasonerSpec" />.
    /// </remarks>
    class DecisionHistorySpec
    {
    public:
        DecisionHistorySpec()
        {
            BuildHistory();
        }

        void BuildHistory()
        {
            _history = DecisionHistory(CycleCount, OptionCount);

            _patrolName = "Patrol";
            _standName = "Stand";
        }

    protected:
        static constexpr int CycleCount = 2;
        static constexpr int OptionCount = 2;

        DecisionHistory _history;

        AiString _patrolName;
        AiString _standName;

        /// <summary>Records one whole cycle holding a single option, selected with the given roll.</summary>
        void RecordCycle(long long cycleIndex, float roll, AiString selectedName)
        {
            DecisionRecord record(selectedName, 0.0f, 1.0f, true);

            _history.BeginCycle(cycleIndex);
            _history.Record(record);
            _history.EndCycle(roll, selectedName);
        }

        // Port only: the parameter an ArgumentOutOfRangeException names, read from the message of the assert the spec
        // program saw last, which holds (Parameter 'name') as .NET's message does, before the actual value's line.
        static std::string ParamNameOfLastAssert()
        {
            const std::string& message = AssertRecorder::GetLastMessage();
            std::size_t start = message.rfind("(Parameter '");

            if (start == std::string::npos)
            {
                return "";
            }

            start += std::string("(Parameter '").size();
            return message.substr(start, message.find('\'', start) - start);
        }

        // Port only: a count written with a comma between each group of three digits, as .NET's N0 format writes it.
        static std::string GroupThousands(long long value)
        {
            std::string digits = std::to_string(value);
            std::string grouped;

            for (std::size_t index = 0; index < digits.size(); index++)
            {
                if (index > 0 && (digits.size() - index) % 3 == 0)
                {
                    grouped += ',';
                }

                grouped += digits[index];
            }

            return grouped;
        }
    };

    TEST_SUITE("DecisionHistorySpec")
    {
        TEST_CASE_FIXTURE(DecisionHistorySpec, "ReadsTheNewestCycleAtZeroCyclesBack")
        {
            RecordCycle(0, 0.25f, _patrolName);
            RecordCycle(1, 0.75f, _standName);

            CHECK(_history.GetCycleCount() == 2);
            CHECK(_history.GetCycleFromNewest(0).GetSelectedName() == _standName);
            CHECK(_history.GetCycleFromNewest(0).GetRoll() == 0.75f);
            CHECK(_history.GetCycleFromNewest(1).GetSelectedName() == _patrolName);
        }

        TEST_CASE_FIXTURE(DecisionHistorySpec, "OverwritesItsOldestCycleWhenFull")
        {
            RecordCycle(0, 0.0f, _patrolName);
            RecordCycle(1, 0.0f, _patrolName);
            RecordCycle(2, 0.0f, _standName);

            CHECK_MESSAGE(_history.GetCycleCount() == CycleCount, "the ring holds its capacity and no more");
            CHECK(_history.GetCycleFromNewest(0).GetCycleIndex() == 2);
            CHECK_MESSAGE(_history.GetCycleFromNewest(1).GetCycleIndex() == 1, "cycle 0 was overwritten");
        }

        TEST_CASE_FIXTURE(DecisionHistorySpec, "CapsRecordsAtItsOptionCapacity")
        {
            DecisionRecord patrol(_patrolName, 0.0f, 3.0f, true);
            DecisionRecord stand(_standName, 0.0f, 1.0f, true);
            DecisionRecord overflow("Overflow", 0.0f, 1.0f, true);

            _history.BeginCycle(0);
            _history.Record(patrol);
            _history.Record(stand);
            _history.Record(overflow);
            _history.EndCycle(0.0f, _patrolName);

            CHECK(_history.GetCycleFromNewest(0).GetRecordCount() == OptionCount);
            CHECK(_history.GetRecordFromNewest(0, 0).GetOptionName() == _patrolName);
            CHECK(_history.GetRecordFromNewest(0, 1).GetOptionName() == _standName);
        }

        TEST_CASE_FIXTURE(DecisionHistorySpec, "RefusesACapacityBelowOne")
        {
            CHECK_ASSERTS(DecisionHistory(0, 4));
            CHECK_ASSERTS(DecisionHistory(16, 0));
        }

        TEST_CASE_FIXTURE(DecisionHistorySpec, "RefusesToReadACycleOutsideTheCyclesRecorded")
        {
            // One cycle in a ring of two, so -1 and 1 cycles back both land on the slot nothing has written.
            RecordCycle(0, 0.0f, _patrolName);

            CHECK_ASSERTS(_history.GetCycleFromNewest(-1));
            CHECK(ParamNameOfLastAssert() == "cyclesBack");
            CHECK_ASSERTS(_history.GetCycleFromNewest(1));
            CHECK(ParamNameOfLastAssert() == "cyclesBack");
        }

        TEST_CASE_FIXTURE(DecisionHistorySpec, "RefusesToReadPastTheOldestCycleOnceTheRingHasWrapped")
        {
            // Three cycles in a ring of two, so cycle 0 is overwritten and two cycles back names a cycle the ring no
            // longer holds. Before the guard that call wrapped round the ring and read cycle 2, the newest, without a
            // word. Once the ring is full CycleCount equals CycleCapacity, so no mutant dies to this test alone; the cycle
            // and record tests on a ring not yet full already kill the guard removed and the wrong bound. What this test
            // holds is the wrapped ring itself, against a guard rewritten to check whether a slot was written rather than
            // CycleCount.
            RecordCycle(0, 0.0f, _patrolName);
            RecordCycle(1, 0.0f, _patrolName);
            RecordCycle(2, 0.0f, _standName);

            CHECK_ASSERTS(_history.GetCycleFromNewest(2));
            CHECK(ParamNameOfLastAssert() == "cyclesBack");
        }

        TEST_CASE_FIXTURE(DecisionHistorySpec, "RefusesToReadARecordFromACycleOutsideTheCyclesRecorded")
        {
            RecordCycle(0, 0.0f, _patrolName);

            CHECK_ASSERTS(_history.GetRecordFromNewest(-1, 0));
            CHECK(ParamNameOfLastAssert() == "cyclesBack");
            CHECK_ASSERTS(_history.GetRecordFromNewest(1, 0));
            CHECK(ParamNameOfLastAssert() == "cyclesBack");
        }

        TEST_CASE_FIXTURE(DecisionHistorySpec, "RefusesToReadARecordAtAnOptionIndexOutsideTheRecordsItsCycleHolds")
        {
            // Each cycle records one option of the two it has room for, so an index of 1 is inside OptionCapacity and
            // outside RecordCount. The newest cycle sits in the second slot, so an unchecked index of -1 stays inside the
            // array, reading the first cycle's unwritten second record slot.
            RecordCycle(0, 0.0f, _patrolName);
            RecordCycle(1, 0.0f, _standName);

            CHECK_ASSERTS(_history.GetRecordFromNewest(0, -1));
            CHECK(ParamNameOfLastAssert() == "optionIndex");
            CHECK_ASSERTS(_history.GetRecordFromNewest(0, 1));
            CHECK(ParamNameOfLastAssert() == "optionIndex");
        }

        TEST_CASE_FIXTURE(DecisionHistorySpec, "AllocatesFiftySixKibibytesAtItsDefaultCapacities")
        {
            // The type's remarks quote a cost per history, and this is where that number comes from. The two structs are
            // measured rather than summed by hand, since the runtime pads DecisionCycle's float before its AiString. One
            // history is built and dropped first, so that type initialization and the JIT are not charged to the one
            // measured.
            const int cycleCapacity = 256;
            const int optionCapacity = 8;

            int recordSize = static_cast<int>(sizeof(DecisionRecord));
            int cycleSize = static_cast<int>(sizeof(DecisionCycle));
            long long arrays = static_cast<long long>(cycleCapacity) * cycleSize +
                               static_cast<long long>(cycleCapacity) * optionCapacity * recordSize;

            static_cast<void>(DecisionHistory());

            std::size_t before = AllocationCounter::GetAllocatedBytes();
            DecisionHistory measured;
            long long allocated = static_cast<long long>(AllocationCounter::GetAllocatedBytes() - before);

            // Port: C# keeps the measured history alive past the measurement for the collector; the C++ one lives to
            // the end of the test.
            static_cast<void>(measured);

            // Port: doctest's MESSAGE takes the text built in a local; it stands for C#'s TestContext.Out.WriteLine.
            std::string report = std::string("DecisionRecord ") + std::to_string(recordSize) + " B, DecisionCycle " +
                                 std::to_string(cycleSize) + " B, " + "arrays " + GroupThousands(arrays) +
                                 " B, construction " + GroupThousands(allocated) + " B";
            MESSAGE(report);

            CHECK(recordSize == 24);
            CHECK(cycleSize == 32);
            CHECK_MESSAGE(arrays == 57344, "the 56 KiB the remarks quote");
            CHECK_MESSAGE(allocated >= arrays, "all of it is allocated at construction");
        }
    }
}
