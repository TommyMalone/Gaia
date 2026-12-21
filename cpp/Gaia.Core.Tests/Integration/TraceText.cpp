#include "Integration/TraceText.h"

#include <memory>

#include <Options/OptionBase.h>
#include <Porting/Invariant.h>

namespace Gaia::Core::Tests::Integration
{
    using Gaia::Core::Options::OptionBase;
    using Gaia::Core::Porting::FormatInvariant;
    using Gaia::Core::Reasoners::ReasonerBase;
    using Gaia::Core::Services::Diagnostics::MonitorSettings;
    using Gaia::Core::Services::Time::Seconds;
    using Gaia::Core::Spatial::Vector3;

    std::string TraceText::Number(float value)
    {
        return FormatInvariant(value);
    }

    std::string TraceText::Number(double value)
    {
        return FormatInvariant(value);
    }

    std::string TraceText::Number(int value)
    {
        return FormatInvariant(value);
    }

    void TraceText::AppendHeader(
        std::string& text,
        std::string_view brainFile,
        int seed,
        int scriptSeed,
        int cycleCount,
        std::string_view actorName,
        Vector3 actorPosition,
        const MonitorSettings& settings)
    {
        text.append("# ").append(FormatName).append(", written by cpp/Reference/GuardTraces.\n");
        text.append("# brain\t").append(brainFile).append("\n");
        text.append("# seed\t").append(Number(seed)).append("\n");
        text.append("# script seed\t").append(Number(scriptSeed)).append("\n");
        text.append("# cycles\t").append(Number(cycleCount)).append("\n");
        text.append("# actor\t").append(actorName);
        AppendVector(text, actorPosition);
        text.append("\n");
        text.append("# monitor\t").append(Number(settings.GetCycleCapacity()));
        text.append("\t").append(Number(settings.GetOptionCapacity()));
        text.append("\t").append(Number(settings.GetDoneWarningWindow()));
        text.append("\t").append(Number(settings.GetNothingEligibleForSelectionWarningWindow())).append("\n");
    }

    void TraceText::AppendLegend(std::string& text)
    {
        text.append("# cycle\tseconds\tevents\tselected\tcalls\tobserved\tthen name:rank:weight for each option\n");
    }

    void TraceText::AppendVector(std::string& text, Vector3 vector)
    {
        text.append("\t").append(Number(vector.GetX()));
        text.append("\t").append(Number(vector.GetY()));
        text.append("\t").append(Number(vector.GetZ()));
    }

    void TraceText::AppendCycle(
        std::string& line,
        int cycle,
        Seconds delta,
        const std::vector<std::string>& events,
        std::string_view selectedName,
        const std::vector<std::string>& calls)
    {
        line.append(Number(cycle));
        line.append("\t").append(Number(delta.GetValue()));

        // Port: string.Join(",", events), written out.
        line.append("\t");
        if (events.empty())
        {
            line.append("-");
        }
        for (std::size_t index = 0; index < events.size(); index++)
        {
            line.append(index == 0 ? "" : ",").append(events[index]);
        }

        line.append("\t").append(selectedName);

        // Port: string.Join(",", calls), written out.
        line.append("\t");
        if (calls.empty())
        {
            line.append("-");
        }
        for (std::size_t index = 0; index < calls.size(); index++)
        {
            line.append(index == 0 ? "" : ",").append(calls[index]);
        }
    }

    void TraceText::AppendOptions(std::string& line, const ReasonerBase& reasoner, std::string_view path)
    {
        for (const std::unique_ptr<OptionBase>& option : reasoner.GetOptions())
        {
            line.append("\t");

            if (path.length() != 0)
            {
                line.append(path).append("/");
            }

            line.append(option->GetName().GetText());
            line.append(":").append(Number(option->GetRank()));
            line.append(":").append(Number(option->GetWeight()));
        }
    }
}
