#include <doctest.h>

#include <Blackboards/BrainBlackboard.h>
#include <Blackboards/WorldBlackboard.h>
#include <DataStores/DataStoreBase.h>
#include <Entities/Actor.h>
#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Services/Random/FixedRandomSource.h>
#include <Services/Time/ManualTimeSource.h>
#include <Specifications/SpecificationNode.h>
#include <Specifications/XmlSpecificationReader.h>
#include <Strings/AiString.h>

#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>

namespace Gaia::Core::Tests::Factories
{
    using Gaia::Core::Blackboards::BrainBlackboard;
    using Gaia::Core::Blackboards::WorldBlackboard;
    using Gaia::Core::DataStores::DataStoreBase;
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Factories::FactorySet;
    using Gaia::Core::Services::Random::FixedRandomSource;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Specifications::SpecificationNode;
    using Gaia::Core::Specifications::XmlSpecificationReader;
    using Gaia::Core::Strings::AiString;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;

    /// <summary>Covers <see cref="AiCreationData" />, its defaults and how a child derivation shares its context.</summary>
    class AiCreationDataSpec
    {
    public:
        AiCreationDataSpec()
        {
            ParseTheTree();
        }

        void ParseTheTree()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _factories = std::make_unique<FactorySet>();

            XmlSpecificationReader reader(*_logSink);
            std::shared_ptr<SpecificationNode> root;
            reader.TryRead(Snippet, "guard.xml", root);

            _root = root;
        }

    protected:
        static constexpr std::string_view Snippet = "<Option Type=\"ConsiderationAndAction\">\n"
                                                    "    <Action Type=\"Pause\" Duration=\"2\"/>\n"
                                                    "</Option>";

        std::unique_ptr<RecordingLogSink> _logSink;
        std::unique_ptr<FactorySet> _factories;
        std::shared_ptr<SpecificationNode> _root;
    };

    TEST_SUITE("AiCreationDataSpec")
    {
        TEST_CASE_FIXTURE(AiCreationDataSpec, "StartsWithTheProperDefaults")
        {
            AiCreationData creationData(*_root, *_factories);

            // Port: with no RTTI, Is.InstanceOf<TraceLogSink> is checked by what the sink does, which is write what it
            // is given to std::clog, where the C# one writes to Trace. Is.InstanceOf on the two sources is checked by
            // address, against the default sources the data holds.
            std::ostringstream traced;
            std::streambuf* standingBuffer = std::clog.rdbuf(traced.rdbuf());
            creationData.ReportError("a line only a TraceLogSink writes to std::clog");
            std::clog.rdbuf(standingBuffer);

            CHECK(traced.str().find("a line only a TraceLogSink writes to std::clog") != std::string::npos);
            CHECK(creationData.GetLogChannel() == AiString::Empty);
            CHECK(&creationData.GetTimeSource() == &creationData.GetDefaultSources()->TimeSource);
            CHECK(&creationData.GetRandomSource() == &creationData.GetDefaultSources()->RandomSource);
            CHECK(creationData.GetBrainBlackboard() == nullptr);
            CHECK(creationData.GetWorldBlackboard() == nullptr);
            CHECK(creationData.GetSelf() == nullptr);
        }

        TEST_CASE_FIXTURE(AiCreationDataSpec, "SpellsTheElementAsTheDocumentDoesInAStoreError")
        {
            // The table keeps the casing it met first, so the name is planted in one casing before the document is
            // parsed in another, and the report shows which spelling it prints.
            AiString planted("Pulley");

            XmlSpecificationReader reader(*_logSink);
            std::shared_ptr<SpecificationNode> root;
            reader.TryRead("<pULLEY Type=\"ByName\" Store=\"Wrold\"/>", "guard.xml", root);

            AiCreationData creationData(*root, *_factories);
            creationData.SetLogSink(*_logSink);

            DataStoreBase* store = nullptr;
            bool wasRead = creationData.TryReadStore(*root, store);

            CHECK_MESSAGE(planted.GetText() == "Pulley", "the table met the name in the planted casing first");
            CHECK(wasRead == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the pULLEY element's Store is not Brain or World, it reads \"Wrold\"",
                  });
        }

        TEST_CASE_FIXTURE(AiCreationDataSpec, "SharesEverythingButTheNodeWithAChild")
        {
            ManualTimeSource timeSource;
            FixedRandomSource randomSource(0.5f);
            BrainBlackboard brainBlackboard;
            WorldBlackboard worldBlackboard;
            Actor guard;
            guard.SetName("Guard");
            AiString guardChannel = "Guard";

            AiCreationData creationData(*_root, *_factories);
            creationData.SetLogSink(*_logSink);
            creationData.SetLogChannel(guardChannel);
            creationData.SetTimeSource(timeSource);
            creationData.SetRandomSource(randomSource);
            creationData.SetBrainBlackboard(&brainBlackboard);
            creationData.SetWorldBlackboard(&worldBlackboard);
            creationData.SetSelf(&guard);

            AiCreationData childData = creationData.ForChild(*_root->GetChildren()[0]);

            CHECK(&childData.GetNode() == _root->GetChildren()[0].get());
            CHECK(&childData.GetFactories() == _factories.get());
            CHECK(&childData.GetLogSink() == _logSink.get());
            CHECK(childData.GetLogChannel() == guardChannel);
            CHECK(&childData.GetTimeSource() == &timeSource);
            CHECK(&childData.GetRandomSource() == &randomSource);
            CHECK(childData.GetBrainBlackboard() == &brainBlackboard);
            CHECK(childData.GetWorldBlackboard() == &worldBlackboard);
            CHECK(childData.GetSelf() == &guard);
        }
    }
}
