#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

#include <doctest.h>

#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Regions/RegionBase.h>

#include "Helpers/LoadingSpecHelpers.h"
#include "Helpers/RecordingLogSink.h"

namespace Gaia::Core::Tests::Regions
{
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Regions::RegionBase;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;

    /// <summary>Covers the loading of every region type, refusing an element with one value that does not read.</summary>
    /// <remarks>
    ///     Each region loads through the factory, which reports the shape's failure after the shape's own error. A
    ///     missing required attribute is refused for every region in FactorySetSpec. Here each one is present and does not
    ///     read.
    /// </remarks>
    class RegionLoadingSpec
    {
    protected:
        /// <summary>Three corners of a footprint, the fewest the factory takes, written as Corner children.</summary>
        static constexpr std::string_view FootprintCorners = "    <Corner Position=\"(0, 0)\"/>\n"
                                                             "    <Corner Position=\"(10, 0)\"/>\n"
                                                             "    <Corner Position=\"(0, 10)\"/>\n";

        /// <summary>Three corners of a footprint, the last with a Position that does not read.</summary>
        static constexpr std::string_view FootprintCornersWithOneUnreadable = "    <Corner Position=\"(0, 0)\"/>\n"
                                                                              "    <Corner Position=\"(10, 0)\"/>\n"
                                                                              "    <Corner Position=\"corner\"/>\n";

        /// <summary>A box's six planes, 1 from its middle each way, the last with a Distance that does not read.</summary>
        static constexpr std::string_view HullPlanesWithOneUnreadable =
            "    <Plane Normal=\"(1, 0, 0)\" Distance=\"1\"/>\n"
            "    <Plane Normal=\"(-1, 0, 0)\" Distance=\"1\"/>\n"
            "    <Plane Normal=\"(0, 1, 0)\" Distance=\"1\"/>\n"
            "    <Plane Normal=\"(0, -1, 0)\" Distance=\"1\"/>\n"
            "    <Plane Normal=\"(0, 0, 1)\" Distance=\"1\"/>\n"
            "    <Plane Normal=\"(0, 0, -1)\" Distance=\"far\"/>\n";

        /// <summary>An OriginTarget child of a type no factory registers.</summary>
        static constexpr std::string_view UnregisteredOriginTarget = "    <OriginTarget Type=\"Nowhere\"/>\n";
    };

    TEST_SUITE("RegionLoadingSpec")
    {
        TEST_CASE_FIXTURE(RegionLoadingSpec, "RefusesEachRegionWithOneValueUnreadable")
        {
            // One case for each region type, each element loadable but for one value that does not read. The value is
            // an Origin or a Rotation, which every shape reads, one of the shape's own, a Corner's Position or a
            // Plane's Distance. The footprints and the hull have as many corners and planes as the factory takes, so
            // only the value refuses them. Three more cases give a circle, a cylinder and a sphere an OriginTarget of a
            // type no factory registers. Each case names where its first error stands and what that error is about.
            // Port: the C# array of (string typeName, string attributes, string children, string refusal) tuples is a
            // vector of std::tuple.
            std::vector<std::tuple<std::string, std::string, std::string, std::string>> cases = {
                {"Box", " Extents=\"(5, 5, 5)\" Rotation=\"sideways\"", "", "Line 1, the Region element's Rotation"},
                {"Capsule", " Radius=\"wide\" HalfHeight=\"5\"", "", "Line 1, the Region element's Radius"},
                {"Circle", " Origin=\"here\" Radius=\"5\"", "", "Line 1, the Region element's Origin"},
                {"ConvexHull", "", std::string(HullPlanesWithOneUnreadable), "Line 7, the Plane element's Distance"},
                {"Cylinder", " Radius=\"5\" HalfHeight=\"tall\"", "", "Line 1, the Region element's HalfHeight"},
                {"ExtrudedPolygon", " HalfHeight=\"tall\"", std::string(FootprintCorners),
                 "Line 1, the Region element's HalfHeight"},
                {"Polygon", "", std::string(FootprintCornersWithOneUnreadable),
                 "Line 4, the Corner element's Position"},
                {"Rectangle", " Extents=\"wide\"", "", "Line 1, the Region element's Extents"},
                {"Sector", " Angle=\"wide\" Range=\"20\" HalfHeight=\"1.5\"", "", "Line 1, the Region element's Angle"},
                {"Sphere", " Radius=\"wide\"", "", "Line 1, the Region element's Radius"},
                {"Circle", " Radius=\"5\"", std::string(UnregisteredOriginTarget),
                 "Line 2, the OriginTarget element's type Nowhere"},
                {"Cylinder", " Radius=\"5\" HalfHeight=\"1.5\"", std::string(UnregisteredOriginTarget),
                 "Line 2, the OriginTarget element's type Nowhere"},
                {"Sphere", " Radius=\"5\"", std::string(UnregisteredOriginTarget),
                 "Line 2, the OriginTarget element's type Nowhere"},
            };

            for (const auto& [typeName, attributes, children, refusal] : cases)
            {
                std::string snippet = children.length() == 0
                                          ? "<Region Type=\"" + typeName + "\"" + attributes + "/>"
                                          : "<Region Type=\"" + typeName + "\"" + attributes + ">\n" + children +
                                                "</Region>";
                RecordingLogSink logSink;
                // Port: the parsed snippet holds the creation data and the node and factory set it points at.
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, logSink);
                AiCreationData& creationData = parsed.CreationData;

                // Port only: the local the C# declares inside the call as out RegionBase? loaded.
                std::unique_ptr<RegionBase> loaded;
                bool wasCreated = creationData.GetFactories().GetRegions().TryCreate(creationData, loaded);

                CHECK_MESSAGE(wasCreated == false, snippet);
                CHECK_MESSAGE(loaded == nullptr, snippet);
                CHECK_MESSAGE(logSink.GetEntries().size() == 2, snippet);
                // Port: FirstOrDefault and LastOrDefault are null on an empty list, which neither assert matches, so an
                // empty list fails each here too.
                CHECK_MESSAGE((!logSink.GetEntries().empty() &&
                               logSink.GetEntries().front().starts_with("Error guard.xml " + refusal + " ")),
                              snippet);
                CHECK_MESSAGE((!logSink.GetEntries().empty() &&
                               logSink.GetEntries().back() == "Error guard.xml Line 1, the Region element's type " +
                                                                   typeName + " failed to initialize"),
                              snippet);
            }
        }
    }
}
