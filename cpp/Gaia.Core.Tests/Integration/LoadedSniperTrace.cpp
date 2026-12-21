#include "Integration/LoadedSniperTrace.h"

#include <algorithm>

#include <Actions/ActionBase.h>
#include <Factories/GaiaLoader.h>
#include <Helpers/RecordAction.h>
#include <Integration/TraceText.h>
#include <Options/OptionBase.h>
#include <Specifications/SpecificationNode.h>
#include <Strings/AiStringTable.h>

namespace Gaia::Core::Tests::Integration
{
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Actions::PauseAction;
    using Gaia::Core::Actions::SubreasonerAction;
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Entities::EntityBase;
    using Gaia::Core::Factories::FactorySet;
    using Gaia::Core::Factories::GaiaLoader;
    using Gaia::Core::Options::OptionBase;
    using Gaia::Core::Reasoners::ReasonerBase;
    using Gaia::Core::Regions::CircleRegion;
    using Gaia::Core::Regions::RectangleRegion;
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

    namespace
    {
        // Port only: Single(option => option.Name.Text == name), written out: the one option of that name, or null when
        // there is none or more than one, where the C# throws.
        OptionBase* SingleOption(const ReasonerBase& reasoner, std::string_view name)
        {
            OptionBase* found = nullptr;
            int count = 0;

            for (const std::unique_ptr<OptionBase>& option : reasoner.GetOptions())
            {
                if (option->GetName().GetText() == name)
                {
                    found = option.get();
                    count++;
                }
            }

            return count == 1 ? found : nullptr;
        }
    }

    LoadedSniperTrace::LoadedSniperTrace(std::string_view configurationText, int seed, const MonitorSettings& settings)
        : _standingStringTableSink(AiStringTable::GetLogSink())
    {
        _timeSource = std::make_unique<ManualTimeSource>();
        _executed = std::make_unique<std::vector<std::string>>();
        _logSink = std::make_unique<RecordingLogSink>();
        _contacts.clear();

        _sniper = std::make_unique<Actor>();
        _sniper->SetName(CharacterName);
        _sniper->SetPosition(SniperSpots[0].Position);

        _killZone = std::make_unique<CircleRegion>();
        _killZone->SetOrigin(KillZoneOrigin);
        _killZone->SetRadius(KillZoneRadius);

        _retreatRoute = std::make_unique<RectangleRegion>();
        _retreatRoute->SetOrigin(RetreatRouteOrigin);
        _retreatRoute->SetExtents(RetreatRouteExtents);

        _factories = std::make_unique<FactorySet>();
        _factories->GetActions().Register(
            "Record", [this]() -> std::unique_ptr<ActionBase> { return std::make_unique<RecordAction>(*_executed); },
            RecordAction::Description());

        // The brain is handed a source of its own, so the loader's master source is never drawn from.
        _masterRandomSource = std::make_unique<Xoshiro128RandomSource>(seed);
        GaiaLoader loader(*_factories, *_timeSource, _masterRandomSource.get(), _logSink.get());

        // Port: the brain and the root the C# declares as Brain? brain and out SpecificationNode? root are locals declared
        // before the calls, and the named arguments self:, randomSource: and diagnostics: are written positionally.
        std::unique_ptr<Brain> brain;
        std::shared_ptr<SpecificationNode> root;
        _randomSource = std::make_unique<Xoshiro128RandomSource>(seed);
        bool loaded = loader.TryParse(configurationText, "sniper.xml", root) &&
                      loader.TryLoadBrain(*root, brain, nullptr, _sniper.get(), nullptr, _randomSource.get(), settings);

        if (!loaded || std::any_of(_logSink->GetEntries().begin(), _logSink->GetEntries().end(),
                                   [](const std::string& entry) { return entry.starts_with("Error"); }))
        {
            // Port: the C# throws an InvalidOperationException holding every entry; IsLoaded answers false instead,
            // and the spec reports the entries.
            return;
        }

        _brain = std::move(brain);
        _sniper->SetBrain(_brain.get());

        _targetsInKillZone = std::make_unique<std::vector<EntityBase*>>();
        _threatsOnRetreatRoute = std::make_unique<std::vector<EntityBase*>>();

        _brain->GetBlackboard().SetBool("IsUnderFire", false);
        _brain->GetBlackboard().SetEntityList("TargetsInKillZone", *_targetsInKillZone);
        _brain->GetBlackboard().SetEntityList("ThreatsOnRetreatRoute", *_threatsOnRetreatRoute);

        _brain->Enable();

        _reasoner = _brain->GetRootReasoner();

        // Port: the casts to SubreasonerAction and PauseAction, which throw for another type in C#, are AsSubreasonerAction
        // and a test of the type's name before a static_cast, since the port has no RTTI. A shot or an aim that is not
        // there leaves the trace not loaded.
        OptionBase* snipe = _reasoner != nullptr ? SingleOption(*_reasoner, "Snipe") : nullptr;
        if (snipe == nullptr || snipe->GetActions().empty())
        {
            return;
        }

        _takeTheShot = snipe->GetActions()[0]->AsSubreasonerAction();
        if (_takeTheShot == nullptr || _takeTheShot->GetReasoner() == nullptr)
        {
            return;
        }

        OptionBase* aimStep = SingleOption(*_takeTheShot->GetReasoner(), "AimStep");
        if (aimStep == nullptr || aimStep->GetActions().empty() || aimStep->GetActions()[0]->GetTypeName() != "PauseAction")
        {
            return;
        }

        _aim = static_cast<PauseAction*>(aimStep->GetActions()[0].get());
        _isLoaded = true;
    }

    LoadedSniperTrace::~LoadedSniperTrace()
    {
        AiStringTable::SetLogSink(_standingStringTableSink);
    }

    bool LoadedSniperTrace::IsLoaded() const
    {
        return _isLoaded;
    }

    const std::vector<std::string>& LoadedSniperTrace::GetLogEntries() const
    {
        return _logSink->GetEntries();
    }

    Vector3 LoadedSniperTrace::GetActorPosition() const
    {
        return _sniper->GetPosition();
    }

    BrainMonitor& LoadedSniperTrace::GetMonitor() const
    {
        return *_brain->GetMonitor();
    }

    std::string LoadedSniperTrace::GetSelectedName() const
    {
        return _reasoner->GetSelectedOption() != nullptr ? _reasoner->GetSelectedOption()->GetName().GetText()
                                                         : std::string("None");
    }

    std::vector<std::string> LoadedSniperTrace::GetContactNames() const
    {
        std::vector<std::string> names;

        for (StubEntity* contact : _contacts)
        {
            names.push_back(contact->GetName().GetText());
        }

        return names;
    }

    int LoadedSniperTrace::GetContactsAppeared() const
    {
        return _contactsAppeared;
    }

    std::string_view LoadedSniperTrace::GetSniperSpot() const
    {
        return _sniperSpot;
    }

    bool LoadedSniperTrace::IsUnderFire() const
    {
        return _isUnderFire;
    }

    std::string LoadedSniperTrace::ContactSpot(const std::string& contactName) const
    {
        auto found = _contactSpots.find(contactName);
        return found != _contactSpots.end() ? found->second : std::string();
    }

    void LoadedSniperTrace::AppendSpots(std::string& text)
    {
        // Port: ContactSpots.Concat(SniperSpots), as two loops in the same order.
        for (const TraceSpot& spot : ContactSpots)
        {
            text.append("# spot\t").append(spot.Name);
            TraceText::AppendVector(text, spot.Position);
            text.append("\n");
        }
        for (const TraceSpot& spot : SniperSpots)
        {
            text.append("# spot\t").append(spot.Name);
            TraceText::AppendVector(text, spot.Position);
            text.append("\n");
        }

        text.append("# region\tKillZone\tcircle");
        TraceText::AppendVector(text, KillZoneOrigin);
        text.append("\t").append(TraceText::Number(KillZoneRadius)).append("\n");

        text.append("# region\tRetreatRoute\trectangle");
        TraceText::AppendVector(text, RetreatRouteOrigin);
        text.append("\t").append(TraceText::Number(RetreatRouteExtents.GetX()));
        text.append("\t").append(TraceText::Number(RetreatRouteExtents.GetY())).append("\n");
    }

    bool LoadedSniperTrace::Apply(std::string_view sniperEvent)
    {
        std::string_view kind = sniperEvent;
        std::optional<std::string> contactName;
        std::optional<std::string> spotName;

        std::size_t at = kind.find('@');
        if (at != std::string_view::npos)
        {
            spotName = std::string(kind.substr(at + 1));
            kind = kind.substr(0, at);
        }

        std::size_t colon = kind.find(':');
        if (colon != std::string_view::npos)
        {
            contactName = std::string(kind.substr(colon + 1));
            kind = kind.substr(0, colon);
        }

        // Port only: the C# reads contactName! and spotName! and throws on a null, a spot that does not exist or a contact
        // that is not there. The replay reports the line instead.
        if (kind == "appear")
        {
            const Vector3* position = spotName.has_value() ? Spot(ContactSpots, *spotName) : nullptr;
            if (!contactName.has_value() || position == nullptr)
            {
                return false;
            }

            _contactsAppeared++;
            _appearedContacts.push_back(std::make_unique<StubEntity>(*contactName));
            _appearedContacts.back()->SetPosition(*position);
            _contacts.push_back(_appearedContacts.back().get());
            _contactSpots[*contactName] = *spotName;
        }
        else if (kind == "move")
        {
            const Vector3* position = spotName.has_value() ? Spot(ContactSpots, *spotName) : nullptr;
            StubEntity* moved = contactName.has_value() ? Contact(*contactName) : nullptr;
            if (moved == nullptr || position == nullptr)
            {
                return false;
            }

            moved->SetPosition(*position);
            _contactSpots[*contactName] = *spotName;
        }
        else if (kind == "vanish")
        {
            StubEntity* lost = contactName.has_value() ? Contact(*contactName) : nullptr;
            if (lost == nullptr)
            {
                return false;
            }

            lost->SetIsValid(false);
            // Port: List.Remove, the first occurrence.
            _contacts.erase(std::find(_contacts.begin(), _contacts.end(), lost));
            _contactSpots.erase(*contactName);
        }
        else if (kind == "fire")
        {
            _isUnderFire = true;
            _brain->GetBlackboard().SetBool("IsUnderFire", true);
        }
        else if (kind == "ceasefire")
        {
            _isUnderFire = false;
            _brain->GetBlackboard().SetBool("IsUnderFire", false);
        }
        else if (kind == "relocate")
        {
            const Vector3* position = spotName.has_value() ? Spot(SniperSpots, *spotName) : nullptr;
            if (position == nullptr)
            {
                return false;
            }

            _sniper->SetPosition(*position);
            // Port: the spot's own name, which lives as long as the program, where the C# keeps the event's text.
            for (const TraceSpot& spot : SniperSpots)
            {
                if (spot.Name == *spotName)
                {
                    _sniperSpot = spot.Name;
                }
            }
        }
        else
        {
            return false;
        }

        return true;
    }

    void LoadedSniperTrace::Cycle(Seconds delta)
    {
        _timeSource->Advance(delta);
        Sense();
        _sniper->Update();
    }

    std::string LoadedSniperTrace::Describe(int cycle, Seconds delta, const std::vector<std::string>& events)
    {
        std::string line;

        TraceText::AppendCycle(line, cycle, delta, events, GetSelectedName(), *_executed);

        ReasonerBase& sequence = *_takeTheShot->GetReasoner();
        line.append("\t");
        line.append("TakeTheShot.Selected=")
            .append(sequence.GetSelectedOption() != nullptr ? sequence.GetSelectedOption()->GetName().GetText()
                                                            : std::string("None"));
        line.append(",TakeTheShot.IsDone=").append(_takeTheShot->IsDone() ? "true" : "false");
        line.append(",Aim.IsDone=").append(_aim->IsDone() ? "true" : "false");

        TraceText::AppendOptions(line, *_reasoner, "");
        TraceText::AppendOptions(line, sequence, "Snipe");

        _executed->clear();
        return line;
    }

    const Vector3* LoadedSniperTrace::Spot(std::span<const TraceSpot> spots, std::string_view name)
    {
        for (const TraceSpot& spot : spots)
        {
            if (spot.Name == name)
            {
                return &spot.Position;
            }
        }

        // Port only: the C# throws an ArgumentException, "No such spot as {name}.".
        return nullptr;
    }

    StubEntity* LoadedSniperTrace::Contact(std::string_view name) const
    {
        auto found = std::find_if(_contacts.begin(), _contacts.end(),
                                  [name](StubEntity* contact) { return contact->GetName().GetText() == name; });
        return found != _contacts.end() ? *found : nullptr;
    }

    void LoadedSniperTrace::Sense()
    {
        _targetsInKillZone->clear();
        _threatsOnRetreatRoute->clear();

        for (EntityBase* contact : _contacts)
        {
            if (!contact->IsValid())
            {
                continue;
            }

            if (_killZone->IsInRegion(contact->GetPosition()))
            {
                _targetsInKillZone->push_back(contact);
            }

            if (_retreatRoute->IsInRegion(contact->GetPosition()))
            {
                _threatsOnRetreatRoute->push_back(contact);
            }
        }
    }
}
