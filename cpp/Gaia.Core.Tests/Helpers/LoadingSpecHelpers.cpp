#include "Helpers/LoadingSpecHelpers.h"

#include <doctest.h>

#include <Specifications/XmlSpecificationReader.h>

namespace Gaia::Core::Tests::Helpers
{
    using Factories::AiCreationData;
    using Factories::FactorySet;
    using Specifications::SpecificationNode;
    using Specifications::XmlSpecificationReader;

    LoadingSpecHelpers::LoadedSnippet LoadingSpecHelpers::ParseForLoad(std::string_view snippet,
                                                                       RecordingLogSink& logSink)
    {
        XmlSpecificationReader reader(logSink);
        // Port only: the local the C# declares inside the call as out SpecificationNode? root.
        std::shared_ptr<SpecificationNode> root;
        reader.TryRead(snippet, "guard.xml", root);

        REQUIRE(root != nullptr);
        auto factories = std::make_unique<FactorySet>();
        AiCreationData creationData(*root, *factories);
        creationData.SetLogSink(logSink);

        return LoadedSnippet{root, std::move(factories), creationData};
    }
}
