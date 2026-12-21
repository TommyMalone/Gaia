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
        std::shared_ptr<SpecificationNode> root;
        reader.TryRead(snippet, "guard.xml", root);

        // Port only: C# stores a null root and fails the test at the first read through it. The C++ fails the test
        // here, rather than read through it.
        REQUIRE(root != nullptr);

        auto factories = std::make_unique<FactorySet>();
        AiCreationData creationData(*root, *factories);
        creationData.SetLogSink(logSink);

        return LoadedSnippet{root, std::move(factories), creationData};
    }
}
