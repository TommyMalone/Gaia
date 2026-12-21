#include "Integration/GuardTrace.h"

#include <algorithm>

#include <Actions/ActionBase.h>
#include <Considerations/ConsiderationBase.h>
#include <Considerations/EntityExistsConsideration.h>
#include <Considerations/TuningConsideration.h>
#include <Helpers/OwnedList.h>
#include <Options/OptionBase.h>
#include <Porting/Invariant.h>
#include <WeightFunctions/BooleanWeightFunction.h>
#include <WeightFunctions/FloatSequenceEntry.h>
#include <WeightFunctions/FloatSequenceWeightFunction.h>
#include <WeightFunctions/WeightValues.h>

namespace Gaia::Core::Tests::Integration
{
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Considerations::EntityExistsConsideration;
    using Gaia::Core::Considerations::ExecutionHistoryConsideration;
    using Gaia::Core::Considerations::FloatVariableConsideration;
    using Gaia::Core::Considerations::TuningConsideration;
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Entities::EntityBase;
    using Gaia::Core::Options::OptionBase;
    using Gaia::Core::Porting::FormatInvariant;
    using Gaia::Core::Reasoners::DualUtilityReasoner;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Services::Time::Seconds;
    using Gaia::Core::WeightFunctions::BooleanWeightFunction;
    using Gaia::Core::WeightFunctions::ConstantWeightFunction;
    using Gaia::Core::WeightFunctions::FloatSequenceEntry;
    using Gaia::Core::WeightFunctions::FloatSequenceWeightFunction;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::MakeOwnedList;
    using Helpers::RecordAction;
    using Helpers::RecordActionFactory;
    using Helpers::RecordingLogSink;
    using Helpers::StubEntity;
    using Helpers::StubOption;

    GuardTrace::GuardTrace(int seed, float rankRetentionFactor)
    {
        _timeSource = std::make_unique<ManualTimeSource>();
        _executed = std::make_unique<std::vector<std::string>>();
        _logSink = std::make_unique<RecordingLogSink>();
        _threats = std::make_unique<std::vector<EntityBase*>>();

        _noiseHeardTime = std::nullopt;
        _alarmHeardTime = std::nullopt;

        _brain = std::make_unique<Brain>();
        _brain->SetLogSink(*_logSink);
        _brain->SetLogChannel(CharacterName);
        _brain->GetBlackboard().SetEntityList("Threats", *_threats);

        _guard = std::make_unique<Actor>();
        _guard->SetName(CharacterName);
        _guard->SetBrain(_brain.get());

        _recordActionFactory = std::make_unique<RecordActionFactory>(*_executed, *_logSink, CharacterName);

        _ownedInvestigateAction = _recordActionFactory->Build("Investigate", false);
        _investigateAction = _ownedInvestigateAction.get();

        _ownedInvestigateHistory = std::make_unique<ExecutionHistoryConsideration>();
        _ownedInvestigateHistory->SetTimeSource(*_timeSource);
        _ownedInvestigateHistory->SetFinishedWeightFunction(VetoWhenFinished());
        _ownedInvestigateHistory->SetRankRetentionFactor(rankRetentionFactor);
        _investigateHistory = _ownedInvestigateHistory.get();

        _randomSource = std::make_unique<Xoshiro128RandomSource>(seed);

        auto reasoner = std::make_unique<DualUtilityReasoner>();
        reasoner->SetRandomSource(*_randomSource);
        reasoner->SetLogSink(*_logSink);
        reasoner->SetLogChannel(CharacterName);
        reasoner->AddOption(BuildFightOption());
        reasoner->AddOption(BuildInvestigateOption());
        reasoner->AddOption(BuildAlarmOption());
        reasoner->AddOption(BuildPatrolOption());
        _reasoner = reasoner.get();

        _brain->SetRootReasoner(std::move(reasoner));
        _brain->Enable();
    }

    std::optional<Seconds> GuardTrace::GetTimeSinceNoise() const
    {
        return _noiseHeardTime.has_value() ? std::optional<Seconds>(_timeSource->GetCurrentTime() - _noiseHeardTime.value())
                                           : std::nullopt;
    }

    int GuardTrace::GetValidThreatCount() const
    {
        return static_cast<int>(
            std::count_if(_threats->begin(), _threats->end(), [](EntityBase* threat) { return threat->IsValid(); }));
    }

    int GuardTrace::GetInvalidThreatCount() const
    {
        return static_cast<int>(
            std::count_if(_threats->begin(), _threats->end(), [](EntityBase* threat) { return !threat->IsValid(); }));
    }

    bool GuardTrace::IsWalking() const
    {
        return _reasoner->GetSelectedOption() != nullptr &&
               _reasoner->GetSelectedOption()->GetName().GetText() == "Investigate" && !_investigateAction->IsDone();
    }

    bool GuardTrace::Apply(std::string_view guardEvent)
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

    void GuardTrace::Cycle(Seconds delta)
    {
        _timeSource->Advance(delta);

        Sense("SecondsSinceNoise", _noiseHeardTime);
        Sense("SecondsSinceAlarm", _alarmHeardTime);

        _guard->Update();
    }

    std::string GuardTrace::Describe(int cycle, Seconds delta, const std::vector<std::string>& events)
    {
        std::string line;

        line.append(FormatInvariant(cycle));
        line.append("\t").append(FormatInvariant(delta.GetValue()));

        line.append("\t");
        if (events.empty())
        {
            line.append("-");
        }
        for (std::size_t index = 0; index < events.size(); index++)
        {
            line.append(index == 0 ? "" : ",").append(events[index]);
        }

        line.append("\t").append(_reasoner->GetSelectedOption() != nullptr
                                     ? _reasoner->GetSelectedOption()->GetName().GetText()
                                     : std::string("None"));

        line.append("\t");
        if (_executed->empty())
        {
            line.append("-");
        }
        for (std::size_t index = 0; index < _executed->size(); index++)
        {
            line.append(index == 0 ? "" : ",").append((*_executed)[index]);
        }

        for (const std::unique_ptr<OptionBase>& option : _reasoner->GetOptions())
        {
            line.append("\t").append(option->GetName().GetText());
            line.append(":").append(FormatInvariant(option->GetRank()));
            line.append(":").append(FormatInvariant(option->GetWeight()));
        }

        _executed->clear();
        return line;
    }

    std::unique_ptr<StubOption> GuardTrace::BuildFightOption()
    {
        WeightValues rankTen(0.0f, 1.0f, 10.0f);
        auto rankTenWhenFound = std::make_unique<BooleanWeightFunction>(rankTen, WeightValues::Vetoed);

        auto threatExists = std::make_unique<EntityExistsConsideration>();
        threatExists->SetDataStore(&_brain->GetBlackboard());
        threatExists->SetVariableName("Threats");
        threatExists->SetWeightFunction(std::move(rankTenWhenFound));

        std::unique_ptr<RecordAction> fight = _recordActionFactory->Build("Fight", false);

        auto option = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(threatExists)),
                                                   MakeOwnedList<ActionBase>(std::move(fight)));
        option->SetName("Fight");
        return option;
    }

    std::unique_ptr<StubOption> GuardTrace::BuildInvestigateOption()
    {
        std::unique_ptr<FloatVariableConsideration> noiseIsRecent = RecentEvent("SecondsSinceNoise");

        auto option = std::make_unique<StubOption>(
            MakeOwnedList<ConsiderationBase>(std::move(noiseIsRecent), std::move(_ownedInvestigateHistory)),
            MakeOwnedList<ActionBase>(std::move(_ownedInvestigateAction)));
        option->SetName("Investigate");
        return option;
    }

    std::unique_ptr<StubOption> GuardTrace::BuildAlarmOption()
    {
        std::unique_ptr<FloatVariableConsideration> alarmIsRecent = RecentEvent("SecondsSinceAlarm");
        std::unique_ptr<RecordAction> alarm = _recordActionFactory->Build("Alarm", false);

        auto option = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(alarmIsRecent)),
                                                   MakeOwnedList<ActionBase>(std::move(alarm)));
        option->SetName("Alarm");
        return option;
    }

    std::unique_ptr<StubOption> GuardTrace::BuildPatrolOption()
    {
        WeightValues rankZero(1.0f, 1.0f, 0.0f);
        auto alwaysRankZero = std::make_unique<TuningConsideration>(rankZero);
        std::unique_ptr<RecordAction> patrol = _recordActionFactory->Build("Patrol", false);

        auto option = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(alwaysRankZero)),
                                                   MakeOwnedList<ActionBase>(std::move(patrol)));
        option->SetName("Patrol");
        return option;
    }

    std::unique_ptr<FloatVariableConsideration> GuardTrace::RecentEvent(std::string_view secondsSinceVariable)
    {
        WeightValues rankFive(0.0f, 1.0f, 5.0f);
        auto recentOnly = std::make_unique<FloatSequenceWeightFunction>(WeightValues::Neutral);
        auto recent = std::make_unique<FloatSequenceEntry>(static_cast<float>(StaysRecentTime.GetValue()), rankFive);
        recentOnly->AddEntry(std::move(recent));

        auto consideration = std::make_unique<FloatVariableConsideration>();
        consideration->SetDataStore(&_brain->GetBlackboard());
        consideration->SetVariableName(secondsSinceVariable);
        consideration->SetWeightFunction(std::move(recentOnly));
        consideration->SetMissingVariableWeights(WeightValues::Vetoed);
        return consideration;
    }

    std::unique_ptr<ConstantWeightFunction> GuardTrace::VetoWhenFinished()
    {
        auto weightFunction = std::make_unique<ConstantWeightFunction>();
        weightFunction->SetWeights(WeightValues::Vetoed);
        return weightFunction;
    }

    void GuardTrace::Sense(std::string_view secondsSinceVariable, std::optional<Seconds> heardTime)
    {
        if (heardTime.has_value())
        {
            Seconds timeSince = _timeSource->GetCurrentTime() - heardTime.value();
            _brain->GetBlackboard().SetFloat(secondsSinceVariable, static_cast<float>(timeSince.GetValue()));
        }
    }
}
