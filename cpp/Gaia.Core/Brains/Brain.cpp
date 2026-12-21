#include "Brains/Brain.h"

#include "Entities/Actor.h"
#include "Factories/ConceptualAbstraction.h"
#include "Factories/FactorySet.h"
#include "Porting/GaiaAssert.h"
#include "Services/Diagnostics/BrainMonitor.h"
#include "Services/Log/LogSinkExtensions.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Brains
{
    using Blackboards::BrainBlackboard;
    using Factories::AiCreationData;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Factories::SlotDescription;
    using Reasoners::ReasonerBase;
    using Services::Diagnostics::BrainMonitor;
    using Services::Log::ILogSink;
    using Specifications::SpecificationNode;
    using Strings::AiString;

    struct Brain::StaticFields
    {
        DescriptionBuilder Builder = DescriptionBuilder("The decisions of one character.");

        SlotDescription ReasonerSlot = Builder.Slot("Reasoner", ConceptualAbstraction::Reasoners, 0, 1);

        ComponentDescription Description = Builder.Build();
    };

    const Brain::StaticFields& Brain::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& Brain::Builder()
    {
        return GetStaticFields().Builder;
    }

    const SlotDescription& Brain::ReasonerSlot()
    {
        return GetStaticFields().ReasonerSlot;
    }

    const ComponentDescription& Brain::Description()
    {
        return GetStaticFields().Description;
    }

    constinit Services::Log::TraceLogSink Brain::DefaultLogSink;

    Brain::Brain() = default;

    Brain::Brain(std::unique_ptr<ReasonerBase> rootReasoner)
    {
        SetRootReasoner(std::move(rootReasoner));
    }

    Brain::~Brain() = default;

    BrainBlackboard& Brain::GetBlackboard()
    {
        return *_blackboard;
    }

    void Brain::SetBlackboard(std::shared_ptr<BrainBlackboard> value)
    {
        if (value == nullptr)
        {
            // Port only: the C# takes a null and fails at the blackboard's first use. The brain keeps the blackboard it
            // holds.
            GAIA_ASSERT(false, "A brain's blackboard cannot be null.");
            return;
        }

        _blackboard = std::move(value);
    }

    const std::shared_ptr<BrainBlackboard>& Brain::GetBlackboardShare() const
    {
        return _blackboard;
    }

    ReasonerBase* Brain::GetRootReasoner() const
    {
        return _rootReasoner.get();
    }

    void Brain::SetRootReasoner(std::unique_ptr<ReasonerBase> value)
    {
        _rootReasoner = std::move(value);
    }

    ILogSink& Brain::GetLogSink() const
    {
        return *_logSink;
    }

    void Brain::SetLogSink(ILogSink& value)
    {
        _logSink = &value;
    }

    AiString Brain::GetLogChannel() const
    {
        return _logChannel;
    }

    void Brain::SetLogChannel(AiString value)
    {
        _logChannel = value;
    }

    bool Brain::IsEnabled() const
    {
        return _isEnabled;
    }

    void Brain::SetIsEnabled(bool value)
    {
        _isEnabled = value;
    }

    BrainMonitor* Brain::GetMonitor() const
    {
        return _monitor;
    }

    void Brain::SetMonitor(BrainMonitor* value)
    {
        _monitor = value;

        if (value != nullptr)
        {
            value->Attach(*this);
        }
    }

    void Brain::SetOwnedMonitor(std::unique_ptr<BrainMonitor> value)
    {
        // Port only: a monitor held before is kept until a new one is attached, so no reasoner names a freed monitor
        // meanwhile. A null value keeps it for as long as the brain lives, since the reasoners still name the monitors it
        // made and record through them, as the collector keeps them alive in C#.
        BrainMonitor* monitor = value.get();
        std::unique_ptr<BrainMonitor> previous;

        if (monitor != nullptr)
        {
            previous = std::move(_ownedMonitor);
            _ownedMonitor = std::move(value);
        }

        SetMonitor(monitor);
    }

    void Brain::SetOwnedRandomSource(std::unique_ptr<Services::Random::IRandomSource> value)
    {
        _ownedRandomSource = std::move(value);
    }

    bool Brain::Init(AiCreationData& creationData)
    {
        if (!Description().RefuseUndescribed(creationData, true))
        {
            return false;
        }

        SpecificationNode& node = creationData.GetNode();

        SetLogSink(creationData.GetLogSink());
        SetLogChannel(creationData.GetSelf() != nullptr ? creationData.GetSelf()->GetName()
                                                        : creationData.GetLogChannel());

        // The blackboard reports through the brain's sink under the brain's channel, so a kind mismatch on a
        // character's own store is filed under that character. A kept blackboard is restamped for its new brain.
        GetBlackboard().SetLogSink(GetLogSink());
        GetBlackboard().SetLogChannel(GetLogChannel());

        // Every child is the one Reasoner, since the description check refused anything else.
        for (const std::shared_ptr<SpecificationNode>& child : node.GetChildren())
        {
            AiCreationData childData = creationData.ForChild(*child);
            childData.SetLogChannel(GetLogChannel());
            childData.SetBrainBlackboard(&GetBlackboard());

            // Port only: the local the C# declares inside the call as out ReasonerBase? rootReasoner.
            std::unique_ptr<ReasonerBase> rootReasoner;

            if (!creationData.GetFactories().GetReasoners().TryCreate(childData, rootReasoner))
            {
                return false;
            }

            SetRootReasoner(std::move(rootReasoner));

            // Port only: the share of the default sources the loaded reasoner may have taken, replaced only with the
            // reasoner, so the brain always keeps the sources of the reasoner it holds.
            _defaultSources = creationData.GetDefaultSources();
        }

        return Description().RefuseShortSlots(creationData);
    }

    void Brain::Enable()
    {
        if (IsEnabled())
        {
            return;
        }

        // Not in C++: the refusal of a brain with a Fault, since the port throws none and no brain faults.

        SetIsEnabled(true);

        if (GetRootReasoner() == nullptr)
        {
            Services::Log::LogWarning(GetLogSink(), GetLogChannel(), "brain enabled with no root reasoner");
        }
        else
        {
            Services::Log::LogMessage(GetLogSink(), GetLogChannel(), "brain enabled");
        }

        if (_monitor != nullptr)
        {
            _monitor->Attach(*this);
        }

        if (GetRootReasoner() != nullptr)
        {
            GetRootReasoner()->Enable();
        }
    }

    void Brain::Disable()
    {
        if (!IsEnabled())
        {
            return;
        }

        SetIsEnabled(false);
        Services::Log::LogMessage(GetLogSink(), GetLogChannel(), "brain disabled");

        if (GetRootReasoner() != nullptr)
        {
            GetRootReasoner()->Disable();
        }
    }

    void Brain::Update()
    {
        if (!IsEnabled())
        {
            return;
        }

        // Not in C++: the FaultPolicy test and the catch that contains a fault, since the port throws none. The cycle
        // runs as it does under FaultPolicy.Rethrow, the C# default.
        RunCycle();
    }

    void Brain::RunCycle()
    {
        if (_monitor != nullptr)
        {
            _monitor->BeginCycle();
        }

        if (GetRootReasoner() != nullptr)
        {
            GetRootReasoner()->Update();
        }
    }
}
