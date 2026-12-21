#include "Factories/AiCreationData.h"

#include "Blackboards/BrainBlackboard.h"
#include "Blackboards/WorldBlackboard.h"
#include "Factories/StoreKind.h"
#include "Porting/Invariant.h"
#include "Services/Log/LogSinkExtensions.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Factories
{
    using Blackboards::BrainBlackboard;
    using Blackboards::WorldBlackboard;
    using DataStores::DataStoreBase;
    using Entities::Actor;
    using Services::Log::ILogSink;
    using Services::Random::IRandomSource;
    using Services::Time::ITimeSource;
    using Specifications::SpecificationNode;
    using Strings::AiString;

    struct AiCreationData::StaticFields
    {
        AttributeDescription StoreAttribute = AttributeDescription::Enumeration<StoreKind>(
            "Store", "Store", ToString(StoreKind::Brain), "Which blackboard holds the value, Brain or World.");
    };

    const AiCreationData::StaticFields& AiCreationData::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const AttributeDescription& AiCreationData::StoreAttribute()
    {
        return GetStaticFields().StoreAttribute;
    }

    constinit Services::Log::TraceLogSink AiCreationData::DefaultLogSink;

    AiCreationData::AiCreationData(SpecificationNode& node, FactorySet& factories)
        : AiCreationData(node, factories, std::make_shared<DefaultSources>())
    {
    }

    AiCreationData::AiCreationData(SpecificationNode& node, FactorySet& factories,
                                   std::shared_ptr<DefaultSources> defaultSources)
        : _defaultSources(std::move(defaultSources))
    {
        _node = &node;
        _factories = &factories;
        _timeSource = &_defaultSources->TimeSource;
        _randomSource = &_defaultSources->RandomSource;
    }

    SpecificationNode& AiCreationData::GetNode() const
    {
        return *_node;
    }

    FactorySet& AiCreationData::GetFactories() const
    {
        return *_factories;
    }

    ILogSink& AiCreationData::GetLogSink() const
    {
        return *_logSink;
    }

    void AiCreationData::SetLogSink(ILogSink& value)
    {
        _logSink = &value;
    }

    AiString AiCreationData::GetLogChannel() const
    {
        return _logChannel;
    }

    void AiCreationData::SetLogChannel(AiString value)
    {
        _logChannel = value;
    }

    ITimeSource& AiCreationData::GetTimeSource() const
    {
        return *_timeSource;
    }

    void AiCreationData::SetTimeSource(ITimeSource& value)
    {
        _timeSource = &value;
    }

    IRandomSource& AiCreationData::GetRandomSource() const
    {
        return *_randomSource;
    }

    void AiCreationData::SetRandomSource(IRandomSource& value)
    {
        _randomSource = &value;
    }

    BrainBlackboard* AiCreationData::GetBrainBlackboard() const
    {
        return _brainBlackboard;
    }

    void AiCreationData::SetBrainBlackboard(BrainBlackboard* value)
    {
        _brainBlackboard = value;
    }

    WorldBlackboard* AiCreationData::GetWorldBlackboard() const
    {
        return _worldBlackboard;
    }

    void AiCreationData::SetWorldBlackboard(WorldBlackboard* value)
    {
        _worldBlackboard = value;
    }

    Actor* AiCreationData::GetSelf() const
    {
        return _self;
    }

    void AiCreationData::SetSelf(Actor* value)
    {
        _self = value;
    }

    AiCreationData AiCreationData::ForChild(SpecificationNode& childNode) const
    {
        // Port: the C# object initializer, the constructor and then the setters in its order. The child shares this
        // data's default sources, where the C# makes new ones that the setters at once replace. So the C++ does not
        // advance the count of default constructions that the C# random source made here advances; a default seed mixes
        // that count with the tick count, so no deterministic result reads it.
        AiCreationData childData(childNode, GetFactories(), _defaultSources);
        childData.SetLogSink(GetLogSink());
        childData.SetLogChannel(GetLogChannel());
        childData.SetTimeSource(GetTimeSource());
        childData.SetRandomSource(GetRandomSource());
        childData.SetBrainBlackboard(GetBrainBlackboard());
        childData.SetWorldBlackboard(GetWorldBlackboard());
        childData.SetSelf(GetSelf());
        return childData;
    }

    bool AiCreationData::TryReadStore(SpecificationNode& node, DataStoreBase*& store) const
    {
        store = GetBrainBlackboard();
        StoreKind kind = StoreKind::Brain;

        if (node.HasAttribute(StoreAttribute().GetName()) && !node.ReadEnumeration(StoreAttribute().GetName(), kind))
        {
            return false;
        }

        if (kind == StoreKind::Brain)
        {
            return true;
        }

        if (GetWorldBlackboard() == nullptr)
        {
            ReportError("Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " + node.GetNameSpelling() +
                        " element's Store is World and no world blackboard was supplied");
            return false;
        }

        store = GetWorldBlackboard();
        return true;
    }

    void AiCreationData::ReportError(std::string_view message) const
    {
        Services::Log::LogError(GetLogSink(), GetNode().GetSourceDocumentName(), message);
    }

    void AiCreationData::ReportWarning(std::string_view message) const
    {
        Services::Log::LogWarning(GetLogSink(), GetNode().GetSourceDocumentName(), message);
    }

    const std::shared_ptr<AiCreationData::DefaultSources>& AiCreationData::GetDefaultSources() const
    {
        return _defaultSources;
    }
}
