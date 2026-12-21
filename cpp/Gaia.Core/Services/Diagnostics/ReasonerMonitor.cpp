#include "Services/Diagnostics/ReasonerMonitor.h"

#include <memory>
#include <utility>
#include <vector>

#include "Options/OptionBase.h"
#include "Porting/Invariant.h"
#include "Reasoners/ReasonerBase.h"
#include "Services/Diagnostics/BrainMonitor.h"
#include "Services/Log/LogSeverity.h"
#include "Services/Log/LogSinkExtensions.h"
#include "Strings/AiString.h"

namespace Gaia::Core::Services::Diagnostics
{
    using Options::OptionBase;
    using Porting::FormatInvariant;
    using Reasoners::ReasonerBase;
    using Services::Log::LogSeverity;
    using Strings::AiString;

    ReasonerMonitor::ReasonerMonitor(const MonitorSettings& settings)
        : _settings(settings), _history(settings.GetCycleCapacity(), settings.GetOptionCapacity())
    {
    }

    const MonitorSettings& ReasonerMonitor::GetSettings() const
    {
        return _settings;
    }

    DecisionHistory& ReasonerMonitor::GetHistory()
    {
        return _history;
    }

    BrainMonitor* ReasonerMonitor::GetBrainMonitor() const
    {
        return _brainMonitor;
    }

    void ReasonerMonitor::SetBrainMonitor(BrainMonitor* value)
    {
        _brainMonitor = value;
    }

    const std::string& ReasonerMonitor::GetPath() const
    {
        return _path;
    }

    void ReasonerMonitor::SetPath(std::string value)
    {
        _path = std::move(value);
    }

    void ReasonerMonitor::OnCycle(ReasonerBase& reasoner)
    {
        _cycleIndex++;

        std::vector<std::unique_ptr<OptionBase>>& options = reasoner.GetMutableOptions();

        if (!_truncationWarningIssued && static_cast<int>(options.size()) > GetHistory().GetOptionCapacity())
        {
            _truncationWarningIssued = true;

            if (reasoner.GetLogSink().IsEnabled(LogSeverity::Warning))
            {
                Services::Log::LogWarning(reasoner.GetLogSink(), reasoner.GetLogChannel(),
                                          Located("the decision history records " +
                                                  FormatInvariant(GetHistory().GetOptionCapacity()) + " of " +
                                                  FormatInvariant(static_cast<int>(options.size())) +
                                                  " options, the rest go unrecorded"));
            }
        }

        GetHistory().BeginCycle(GetBrainMonitor() != nullptr ? GetBrainMonitor()->GetCycleIndex() : _cycleIndex);

        for (const std::unique_ptr<OptionBase>& option : options)
        {
            GetHistory().Record(DecisionRecord(option->GetName(), option->GetRank(), option->GetWeightBeforeScreening(),
                                               option->PassesScreening()));
        }

        GetHistory().EndCycle(reasoner.GetLastDecisionRoll(), reasoner.GetSelectedOption() != nullptr
                                                                  ? reasoner.GetSelectedOption()->GetName()
                                                                  : AiString::Empty);

        WarnAboutDoneOption(reasoner);
        WarnAboutNothingSelected(reasoner);
    }

    void ReasonerMonitor::WarnAboutDoneOption(ReasonerBase& reasoner)
    {
        OptionBase* selected = reasoner.GetSelectedOption();

        if (GetSettings().GetDoneWarningWindow() <= 0 || selected == nullptr || !selected->IsDone())
        {
            _doneOption = nullptr;
            _cyclesSelectedAndDone = 0;
            return;
        }

        if (selected != _doneOption)
        {
            _doneOption = selected;
            _cyclesSelectedAndDone = 0;
        }

        _cyclesSelectedAndDone++;

        if (_cyclesSelectedAndDone == GetSettings().GetDoneWarningWindow() &&
            reasoner.GetLogSink().IsEnabled(LogSeverity::Warning))
        {
            Services::Log::LogWarning(reasoner.GetLogSink(), reasoner.GetLogChannel(),
                                      Located("the " + selected->GetName().GetText() + " option has been done for " +
                                              FormatInvariant(GetSettings().GetDoneWarningWindow()) +
                                              " cycles with nothing ending it, a finished veto may be missing"));
        }
    }

    void ReasonerMonitor::WarnAboutNothingSelected(ReasonerBase& reasoner)
    {
        if (GetSettings().GetNothingEligibleForSelectionWarningWindow() <= 0 || reasoner.GetSelectedOption() != nullptr ||
            reasoner.GetMutableOptions().empty() || reasoner.IsDone())
        {
            _cyclesNothingSelected = 0;
            return;
        }

        _cyclesNothingSelected++;

        if (_cyclesNothingSelected == GetSettings().GetNothingEligibleForSelectionWarningWindow() &&
            reasoner.GetLogSink().IsEnabled(LogSeverity::Warning))
        {
            Services::Log::LogWarning(
                reasoner.GetLogSink(), reasoner.GetLogChannel(),
                Located("nothing has been selectable for " +
                        FormatInvariant(GetSettings().GetNothingEligibleForSelectionWarningWindow()) +
                        " cycles, every option is vetoed or scores nothing"));
        }
    }

    std::string ReasonerMonitor::Located(std::string message) const
    {
        return GetPath().empty() ? message : GetPath() + ", " + message;
    }
}
