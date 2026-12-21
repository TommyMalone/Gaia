#pragma once

// Port only: this file has no C# twin. The C# host specs read sniper.xml from beside the test assembly, where the
// project copies it, with Path.Combine and File.ReadAllText. The C++ host specs read the C# test project's own file in
// place, through the directory the build defines as GAIA_INTEGRATION_DIRECTORY, as Gaia.Core.Tests does.

#include <string>
#include <string_view>

namespace Gaia::Core::HostSpecs::Helpers
{
    /// <summary>Finds and reads the shipped configurations the host specs load.</summary>
    class IntegrationFiles
    {
    public:
        IntegrationFiles() = delete;

        /// <summary>The path of the named file in the C# test project's Integration folder.</summary>
        static std::string PathOf(std::string_view fileName);

        /// <summary>The whole text of the file, without a byte order mark, as File.ReadAllText reads it.</summary>
        static std::string ReadAllText(std::string_view path);
    };
}
