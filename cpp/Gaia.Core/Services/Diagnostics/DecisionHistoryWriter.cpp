#include "Services/Diagnostics/DecisionHistoryWriter.h"

#include "Porting/Invariant.h"
#include "Services/Diagnostics/DecisionCycle.h"
#include "Services/Diagnostics/DecisionRecord.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::Services::Diagnostics
{
    using Porting::FormatInvariant;
    using WeightFunctions::WeightValues;

    void DecisionHistoryWriter::Write(const BrainMonitor& brainMonitor, std::ostream& writer)
    {
        WriteLegend(writer);
        writer << "brain\t" + brainMonitor.GetLogChannel().GetText() + "\t" +
                      FormatInvariant(brainMonitor.GetCycleIndex()) + "\n";

        for (ReasonerMonitor* reasonerMonitor : brainMonitor.GetReasonerMonitors())
        {
            WriteReasoner(writer, reasonerMonitor->GetPath(), reasonerMonitor->GetHistory());
        }
    }

    void DecisionHistoryWriter::Write(ReasonerMonitor& reasonerMonitor, std::ostream& writer)
    {
        WriteLegend(writer);
        WriteReasoner(writer, reasonerMonitor.GetPath(), reasonerMonitor.GetHistory());
    }

    void DecisionHistoryWriter::Write(const DecisionHistory& history, std::ostream& writer)
    {
        WriteLegend(writer);
        WriteReasoner(writer, "", history);
    }

    void DecisionHistoryWriter::WriteLegend(std::ostream& writer)
    {
        writer << "# " + std::string(FormatName) + "\n";
        writer << "# brain\tchannel\tcycles\n";
        writer << "# reasoner\tpath\tcycles\tcycleCapacity\toptionCapacity\n";
        writer << "# cycle\tindex\troll\tselected\trecords\n";
        writer << "# record\toption\trank\tweight\tpassedScreening\n";
    }

    void DecisionHistoryWriter::WriteReasoner(std::ostream& writer, std::string_view path,
                                              const DecisionHistory& history)
    {
        writer << "reasoner\t" + std::string(path) + "\t" + FormatInvariant(history.GetCycleCount()) + "\t" +
                      FormatInvariant(history.GetCycleCapacity()) + "\t" + FormatInvariant(history.GetOptionCapacity()) +
                      "\n";

        for (int cyclesBack = history.GetCycleCount() - 1; cyclesBack >= 0; cyclesBack--)
        {
            DecisionCycle cycle = history.GetCycleFromNewest(cyclesBack);
            std::string selected = cycle.GetSelectedName().GetText();

            writer << "cycle\t" + FormatInvariant(cycle.GetCycleIndex()) + "\t" + Number(cycle.GetRoll()) + "\t" +
                          selected + "\t" + FormatInvariant(cycle.GetRecordCount()) + "\n";

            for (int optionIndex = 0; optionIndex < cycle.GetRecordCount(); optionIndex++)
            {
                DecisionRecord record = history.GetRecordFromNewest(cyclesBack, optionIndex);
                std::string option = record.GetOptionName().GetText();
                std::string rank = record.GetRank() == WeightValues::NoRank ? "none" : Number(record.GetRank());
                std::string passedScreening = record.PassedScreening() ? "true" : "false";

                writer << "record\t" + option + "\t" + rank + "\t" + Number(record.GetWeight()) + "\t" +
                              passedScreening + "\n";
            }
        }
    }

    std::string DecisionHistoryWriter::Number(float value)
    {
        // Port: number text, the C# writes value.ToString("G9", CultureInfo.InvariantCulture). The C++ writes the shortest
        // text that reads back as the same float, which is what the summary asks of it (see "Number text" in PORTING.md).
        return Porting::FormatInvariant(value);
    }
}
