#pragma once

// Port only: this file has no C# twin. The C# specs read guard.xml and sniper.xml from beside the test assembly, where
// the project copies them, with Path.Combine and File.ReadAllText. The C++ specs read the C# project's own files in
// place, through the directory the build defines as GAIA_INTEGRATION_DIRECTORY.

#include <string>
#include <string_view>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>Finds and reads the C# project's integration files, which the specs load as a game would.</summary>
    class IntegrationFiles
    {
    public:
        IntegrationFiles() = delete;

        /// <summary>The path of the named file in Gaia.Core.Tests/Integration.</summary>
        static std::string PathOf(std::string_view fileName);

        /// <summary>
        ///     The whole text of the file at the path, as File.ReadAllText gives it: a UTF-8 byte order mark at its start
        ///     is dropped, and the line ends are left as the file has them.
        /// </summary>
        /// <remarks>
        ///     This matches File.ReadAllText for UTF-8 files only, which the integration files are. Every other byte is
        ///     passed through, where File.ReadAllText also decodes a file that starts with a UTF-16 or UTF-32 byte order
        ///     mark and replaces malformed UTF-8 with U+FFFD.
        /// </remarks>
        static std::string ReadAllText(std::string_view path);
    };
}
