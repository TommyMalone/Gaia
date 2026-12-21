#pragma once

#include <memory>
#include <string_view>

#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Specifications/SpecificationNode.h>

#include "Helpers/RecordingLogSink.h"

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>Builds the creation data a loading test hands to an Init.</summary>
    /// <remarks>
    ///     The source name is fixed at guard.xml, so every loading spec asserts its errors under one prefix whatever its
    ///     snippet configures.
    /// </remarks>
    class LoadingSpecHelpers final
    {
    public:
        // Port only: LoadedSnippet, the parsed root and the factory set the creation data points at, kept beside it so
        // they live as long as it does. The C# data holds the two itself. A LoadedSnippet moves without its data
        // pointing anywhere new, since both are held on the heap.
        struct LoadedSnippet
        {
            std::shared_ptr<Specifications::SpecificationNode> Root;
            std::unique_ptr<Factories::FactorySet> Factories;
            Factories::AiCreationData CreationData;
        };

        // Port only: the deleted constructor, since C# declares the class static.
        LoadingSpecHelpers() = delete;

        // Internal to the library.
        /// <summary>Parses the snippet and wraps its root node in creation data reporting to the sink.</summary>
        /// <remarks>
        ///     Port: the creation data is LoadedSnippet's CreationData. A snippet the reader refuses is a spec mistake. The
        ///     C# passes the null root into the data, and the test fails at the first read of its Node; the C++ fails the
        ///     test before the root is read.
        /// </remarks>
        static LoadedSnippet ParseForLoad(std::string_view snippet, RecordingLogSink& logSink);
    };
}
