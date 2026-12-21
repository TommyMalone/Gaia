#include "Integration/LoadedGuardTrace.h"

#include <algorithm>

#include <Actions/ActionBase.h>
#include <Factories/GaiaLoader.h>
#include <Integration/TraceText.h>
#include <Options/OptionBase.h>
#include <Specifications/SpecificationNode.h>
#include <Strings/AiStringTable.h>

namespace Gaia::Core::Tests::Integration
{
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Entities::EntityBase;
    using Gaia::Core::Factories::FactorySet;
    using Gaia::Core::Factories::GaiaLoader;
    using Gaia::Core::Services::Diagnostics::BrainMonitor;
    using Gaia::Core::Services::Diagnostics::MonitorSettings;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Services::Time::Seconds;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Specifications::SpecificationNode;
    using Gaia::Core::Strings::AiStringTable;
    using Helpers::RecordAction;
    using Helpers::RecordingLogSink;
    using Helpers::StubEntity;

    LoadedGuardTrace::LoadedGuardTrace(std::string_view configurationText, int seed, const MonitorSettings& settings)
        : _standingStringTableSink(AiStringTable::GetLogSink())
    {
        _timeSource = std::make_unique<ManualTimeSource>();
        _executed = std::make_unique<std::vector<std::string>>();
        _logSink = std::make_unique<RecordingLogSink>();
        _recordActions.clear();
        _threats = std::make_unique<std::vector<EntityBase*>>();
        _noiseHeardTime = std::nullopt;
        _alarmHeardTime = std::nullopt;

        _guard = std::make_unique<Actor>();
        _guard->SetName(CharacterName);

        _factories = std::make_unique<FactorySet>();
        _factories->GetActions().Register(
            "Record",
            [this]() -> std::unique_ptr<ActionBase>
            {
                auto action = std::make_unique<RecordAction>(*_executed);
                _recordActions.push_back(action.get());
                return action;
            },
            RecordAction::Description());

        // The brain is handed a source of its own, so the loader's master source is never drawn from.
        _masterRandomSource = std::make_unique<Xoshiro128RandomSource>(seed);
        GaiaLoader loader(*_factories, *_timeSource, _masterRandomSource.get(), _logSink.get());

        // Port: the brain and the root the C# declares as Brain? brain and out SpecificationNode? root are locals declared
        // before the calls, and the named arguments self:, randomSource: and diagnostics: are written positionally.
        std::unique_ptr<Brain> brain;
        std::shared_ptr<SpecificationNode> root;
        _randomSource = std::make_unique<Xoshiro128RandomSource>(seed);
        bool loaded = loader.TryParse(configurationText, "guard.xml", root) &&
                      loader.TryLoadBrain(*root, brain, nullptr, _guard.get(), nullptr, _randomSource.get(), settings);

        if (!loaded || std::any_of(_logSink->GetEntries().begin(), _logSink->GetEntries().end(),
                                   [](const std::string& entry) { return entry.starts_with("Error"); }))
        {
            // Port: the C# throws an InvalidOperationException holding every entry; IsLoaded answers false instead,
            // and the spec reports the entries.
            return;
        }

        _brain = std::move(brain);
        _guard->SetBrain(_brain.get());

        _brain->GetBlackboard().SetEntityList("Threats", *_threats);

        _brain->Enable();

        _reasoner = _brain->GetRootReasoner();

        // Port: Single, written out. It throws unless exactly one action is named Investigate; the trace then stays not
        // loaded.
        int investigateCount = 0;
        for (RecordAction* action : _recordActions)
        {
            if (action->GetName().GetText() == "Investigate")
            {
                _investigateAction = action;
                investigateCount++;
            }
        }

        _isLoaded = _reasoner != nullptr && investigateCount == 1;
    }

    LoadedGuardTrace::~LoadedGuardTrace()
    {
        AiStringTable::SetLogSink(_standingStringTableSink);
    }

    bool LoadedGuardTrace::IsLoaded() const
    {
        return _isLoaded;
    }

    const std::vector<std::string>& LoadedGuardTrace::GetLogEntries() const
    {
        return _logSink->GetEntries();
    }

    Vector3 LoadedGuardTrace::GetActorPosition() const
    {
        return _guard->GetPosition();
    }

    BrainMonitor& LoadedGuardTrace::GetMonitor() const
    {
        return *_brain->GetMonitor();
    }

    std::string LoadedGuardTrace::GetSelectedName() const
    {
        return _reasoner->GetSelectedOption() != nullptr ? _reasoner->GetSelectedOption()->GetName().GetText()
                                                         : std::string("None");
    }

    std::optional<Seconds> LoadedGuardTrace::GetTimeSinceNoise() const
    {
        return _noiseHeardTime.has_value() ? std::optional<Seconds>(_timeSource->GetCurrentTime() - _noiseHeardTime.value())
                                           : std::nullopt;
    }

    int LoadedGuardTrace::GetValidThreatCount() const
    {
        return static_cast<int>(
            std::count_if(_threats->begin(), _threats->end(), [](EntityBase* threat) { return threat->IsValid(); }));
    }

    int LoadedGuardTrace::GetInvalidThreatCount() const
    {
        return static_cast<int>(
            std::count_if(_threats->begin(), _threats->end(), [](EntityBase* threat) { return !threat->IsValid(); }));
    }

    bool LoadedGuardTrace::IsWalking() const
    {
        return _reasoner->GetSelectedOption() != nullptr &&
               _reasoner->GetSelectedOption()->GetName().GetText() == "Investigate" && !_investigateAction->IsDone();
    }

    bool LoadedGuardTrace::Apply(std::string_view guardEvent)
    {
        if (guardEvent == "noise")
        {
            _noiseHeardTime = _timeSource->GetCurrentTime();
            _investigateAction->SetDone(false);
        }
        else if (guardEvent == "alarm")
        {
            _alarmHeardTime = _timeSource->GetCurrentTime();
        }
        else if (guardEvent == "appear")
        {
            _threatsAppeared++;
            _appearedThreats.push_back(std::make_unique<StubEntity>("Intruder" + std::to_string(_threatsAppeared)));
            _threats->push_back(_appearedThreats.back().get());
        }
        else if (guardEvent == "vanish")
        {
            auto firstValid =
                std::find_if(_threats->begin(), _threats->end(), [](EntityBase* threat) { return threat->IsValid(); });

            // Port only: First throws when no threat is valid. The replay reports the line instead of reading past the end.
            if (firstValid == _threats->end())
            {
                return false;
            }

            (*firstValid)->SetIsValid(false);
        }
        else if (guardEvent == "clear")
        {
            std::erase_if(*_threats, [](EntityBase* threat) { return !threat->IsValid(); });
        }
        else if (guardEvent == "arrive")
        {
            _investigateAction->SetDone(true);
        }
        else
        {
            return false;
        }

        return true;
    }

    void LoadedGuardTrace::Cycle(Seconds delta)
    {
        _timeSource->Advance(delta);

        Sense("SecondsSinceNoise", _noiseHeardTime);
        Sense("SecondsSinceAlarm", _alarmHeardTime);

        _guard->Update();
    }

    std::string LoadedGuardTrace::Describe(int cycle, Seconds delta, const std::vector<std::string>& events)
    {
        std::string line;

        TraceText::AppendCycle(line, cycle, delta, events, GetSelectedName(), *_executed);
        line.append("\t").append("-");
        TraceText::AppendOptions(line, *_reasoner, "");

        _executed->clear();
        return line;
    }

    void LoadedGuardTrace::Sense(std::string_view secondsSinceVariable, std::optional<Seconds> heardTime)
    {
        if (heardTime.has_value())
        {
            Seconds timeSince = _timeSource->GetCurrentTime() - heardTime.value();
            _brain->GetBlackboard().SetFloat(secondsSinceVariable, static_cast<float>(timeSince.GetValue()));
        }
    }
}
