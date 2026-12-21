#include "Factories/GaiaLoader.h"

#include <string>

#include "Blackboards/BrainBlackboard.h"
#include "Brains/Brain.h"
#include "Entities/Actor.h"
#include "Factories/AiCreationData.h"
#include "Factories/FactorySet.h"
#include "Porting/Invariant.h"
#include "Services/Diagnostics/BrainMonitor.h"
#include "Services/Log/LogSinkExtensions.h"
#include "Strings/AiStringTable.h"

namespace Gaia::Core::Factories
{
    using Blackboards::BrainBlackboard;
    using Blackboards::WorldBlackboard;
    using Brains::Brain;
    using Entities::Actor;
    using Services::Diagnostics::BrainMonitor;
    using Services::Diagnostics::MonitorSettings;
    using Services::Log::ILogSink;
    using Services::Random::IRandomSource;
    using Services::Random::Xoshiro128RandomSource;
    using Services::Time::ITimeSource;
    using Specifications::SpecificationNode;
    using Specifications::XmlSpecificationReader;
    using Strings::AiString;
    using Strings::AiStringTable;

    AiString GaiaLoader::GaiaChannel()
    {
        static const AiString gaiaChannel = "Gaia";
        return gaiaChannel;
    }

    AiString GaiaLoader::RootName()
    {
        static const AiString rootName = FactorySet::RootName;
        return rootName;
    }

    constinit Services::Log::TraceLogSink GaiaLoader::DefaultLogSink;

    GaiaLoader::GaiaLoader(
        FactorySet& factories,
        ITimeSource& timeSource,
        IRandomSource* randomSource,
        ILogSink* logSink)
    {
        _factories = &factories;
        _timeSource = &timeSource;
        _logSink = logSink != nullptr ? logSink : &DefaultLogSink;

        // The string table reports a hash collision through AiStringTable.LogSink, which the whole process shares.
        // The loader points it at the host's sink, which shows its messages in every build, rather than leaving it
        // on TraceLogSink, whose Trace output Unity's Console never shows and Godot's Output panel shows only in
        // the editor and in a debug export.
        AiStringTable::SetLogSink(*_logSink);
        _reader = std::make_unique<XmlSpecificationReader>(*_logSink);

        if (randomSource == nullptr)
        {
            // Port: the loader owns the master source it makes, in _defaultRandomSource.
            _defaultRandomSource = std::make_unique<Xoshiro128RandomSource>();
            Xoshiro128RandomSource& seededSource = *_defaultRandomSource;
            _randomSource = &seededSource;
            _masterSeed = seededSource.GetSeed();
            Services::Log::LogMessage(*_logSink, GaiaChannel(),
                                      "random seed " + Porting::FormatInvariant(seededSource.GetSeed()));
        }
        else
        {
            _randomSource = randomSource;

            // Port: the type test randomSource is Xoshiro128RandomSource seedKnown asks AsXoshiro128RandomSource, since
            // the port has no RTTI.
            Xoshiro128RandomSource* seedKnown = randomSource->AsXoshiro128RandomSource();

            if (seedKnown != nullptr)
            {
                _masterSeed = seedKnown->GetSeed();
            }
        }
    }

    const std::optional<MonitorSettings>& GaiaLoader::GetDiagnostics() const
    {
        return _diagnostics;
    }

    void GaiaLoader::SetDiagnostics(std::optional<MonitorSettings> value)
    {
        _diagnostics = std::move(value);
    }

    bool GaiaLoader::TryLoadBrain(
        std::string_view configurationText,
        std::string_view sourceDocumentName,
        std::unique_ptr<Brain>& brain,
        WorldBlackboard* worldBlackboard,
        Actor* self,
        std::shared_ptr<BrainBlackboard> brainBlackboard,
        IRandomSource* randomSource,
        std::optional<MonitorSettings> diagnostics)
    {
        brain = nullptr;

        // Port: the root the C# declares inside the call as out SpecificationNode? root is a named local.
        std::shared_ptr<SpecificationNode> root;

        if (!TryParse(configurationText, sourceDocumentName, root))
        {
            return false;
        }

        return TryLoadBrain(*root, brain, worldBlackboard, self, std::move(brainBlackboard), randomSource,
                            std::move(diagnostics));
    }

    bool GaiaLoader::TryLoadBrain(
        SpecificationNode& root,
        std::unique_ptr<Brain>& brain,
        WorldBlackboard* worldBlackboard,
        Actor* self,
        std::shared_ptr<BrainBlackboard> brainBlackboard,
        IRandomSource* randomSource,
        std::optional<MonitorSettings> diagnostics)
    {
        brain = nullptr;

        AiCreationData creationData(root, *_factories);
        creationData.SetLogSink(*_logSink);
        creationData.SetTimeSource(*_timeSource);

        // Port: the source DeriveBrainSource makes is held in a named local until the brain takes it, since the brain
        // must own what its components read. In C# the collector keeps it alive.
        std::unique_ptr<IRandomSource> derivedSource = randomSource != nullptr ? nullptr : DeriveBrainSource(self);
        creationData.SetRandomSource(randomSource != nullptr ? *randomSource : *derivedSource);
        creationData.SetWorldBlackboard(worldBlackboard);
        creationData.SetSelf(self);

        if (root.GetName() != RootName())
        {
            creationData.ReportError("Line " + Porting::FormatInvariant(root.GetLineNumber()) + ", the " +
                                     root.GetNameSpelling() + " element is not a " + std::string(FactorySet::RootName) +
                                     " element, which a document's root is");
            return false;
        }

        // Port: the brain is held through a std::unique_ptr, which hands it out through brain.
        std::unique_ptr<Brain> loaded = std::make_unique<Brain>();

        if (brainBlackboard != nullptr)
        {
            loaded->SetBlackboard(std::move(brainBlackboard));
        }

        // Port only: the brain owns the source derived for it, which the components it loads read.
        if (derivedSource != nullptr)
        {
            loaded->SetOwnedRandomSource(std::move(derivedSource));
        }

        if (!loaded->Init(creationData))
        {
            return false;
        }

        // Not in C++: loaded.FaultPolicy = FaultPolicy, since the port throws none and Brain has no FaultPolicy.

        std::optional<MonitorSettings> settings = diagnostics.has_value() ? diagnostics : GetDiagnostics();

        if (settings.has_value())
        {
            // Port: the brain owns the monitor the loader makes for it, through SetOwnedMonitor.
            loaded->SetOwnedMonitor(std::make_unique<BrainMonitor>(*settings));
        }

        brain = std::move(loaded);
        return true;
    }

    bool GaiaLoader::TryParse(std::string_view configurationText, std::string_view sourceDocumentName,
                              std::shared_ptr<SpecificationNode>& root)
    {
        return _reader->TryRead(configurationText, sourceDocumentName, root);
    }

    std::unique_ptr<IRandomSource> GaiaLoader::DeriveBrainSource(Actor* self)
    {
        if (self != nullptr && !self->GetName().IsEmpty() && _masterSeed.has_value())
        {
            return std::make_unique<Xoshiro128RandomSource>(
                Xoshiro128RandomSource::DeriveSeed(_masterSeed.value(), self->GetName()));
        }

        return std::make_unique<Xoshiro128RandomSource>(_randomSource->NextInt());
    }
}
