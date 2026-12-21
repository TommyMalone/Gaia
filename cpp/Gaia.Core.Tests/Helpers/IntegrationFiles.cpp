// Port only: this file has no C# twin. See IntegrationFiles.h.

#include "Helpers/IntegrationFiles.h"

#include <fstream>
#include <iterator>

#include <doctest.h>

namespace Gaia::Core::Tests::Helpers
{
    std::string IntegrationFiles::PathOf(std::string_view fileName)
    {
        return std::string(GAIA_INTEGRATION_DIRECTORY) + "/" + std::string(fileName);
    }

    std::string IntegrationFiles::ReadAllText(std::string_view path)
    {
        std::ifstream file{std::string(path), std::ios::binary};

        // File.ReadAllText throws when the file is missing; the spec stops here instead of comparing with no text.
        REQUIRE_MESSAGE(file.is_open(), "the file " << std::string(path) << " opens");

        std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

        if (text.compare(0, 3, "\xEF\xBB\xBF") == 0)
        {
            text.erase(0, 3);
        }

        return text;
    }
}
