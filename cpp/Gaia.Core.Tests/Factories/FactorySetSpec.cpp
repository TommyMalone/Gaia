#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Considerations/ConsiderationBase.h>
#include <Factories/AiCreationData.h>
#include <Factories/ComponentDescription.h>
#include <Factories/ConceptualAbstraction.h>
#include <Factories/FactorySet.h>
#include <Factories/IComponentFactory.h>
#include <Factories/SlotDescription.h>
#include <Helpers/AssertRecorder.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Options/OptionBase.h>
#include <Porting/EnumerationNames.h>
#include <Reasoners/ReasonerBase.h>
#include <Regions/ConvexHullRegion.h>
#include <Regions/PolygonRegionBase.h>
#include <Regions/RegionBase.h>
#include <Strings/AiString.h>
#include <Targets/TargetBase.h>
#include <WeightFunctions/WeightFunctionBase.h>

#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace Gaia::Core::Tests::Factories
{
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Factories::ComponentDescription;
    using Gaia::Core::Factories::ConceptualAbstraction;
    using Gaia::Core::Factories::FactorySet;
    using Gaia::Core::Factories::IComponentFactory;
    using Gaia::Core::Factories::SlotDescription;
    using Gaia::Core::Options::OptionBase;
    using Gaia::Core::Porting::GetEnumValues;
    using Gaia::Core::Reasoners::ReasonerBase;
    using Gaia::Core::Regions::ConvexHullRegion;
    using Gaia::Core::Regions::PolygonRegionBase;
    using Gaia::Core::Regions::RegionBase;
    using Gaia::Core::Strings::AiString;
    using Gaia::Core::Targets::TargetBase;
    using Gaia::Core::WeightFunctions::WeightFunctionBase;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;

    /// <summary>
    ///     Covers <see cref="FactorySet" />, the built-in registrations its constructor installs, the order and spelling
    ///     it lists them in, the root's name, and what every registered type refuses through its description.
    /// </summary>
    /// <remarks>
    ///     The sweeps over every registered type walk <see cref="ConceptualAbstraction" /> through Enum.GetValues, so a
    ///     factory added later is swept without this spec naming it. Each sweep builds the element through its abstraction's
    ///     factory, since the factory is what runs the description check.
    /// </remarks>
    // Port: Enum.GetValues is Porting::GetEnumValues over the enum's table, and a component's type is the C# type name
    // it gives, as Is.InstanceOf reads it.
    class FactorySetSpec
    {
    public:
        FactorySetSpec()
        {
            BuildSink();
        }

        void BuildSink()
        {
            _logSink = std::make_unique<RecordingLogSink>();
        }

    protected:
        // Port only: an entry of BuiltInRegions, the C# tuple (string typeName, string attributes, string ownChildren,
        // Type componentType), with the type given by its name.
        using RegionEntry = std::tuple<std::string, std::string, std::string, std::string>;

        // Port only: an entry of an AssertMissingAttributeRefused catalog, the C# tuple (string typeName, string
        // extraAttributes, string missingAttribute).
        using MissingAttributeEntry = std::tuple<std::string, std::string, std::string>;

        /// <summary>How many types the constructor registers, which the sweeps over every type hold themselves to.</summary>
        static constexpr int BuiltInTypeCount = 33;

        /// <summary>The element name a sweep writes for each abstraction, which is the name the reports print.</summary>
        // Port: the static readonly field is a function holding the map as a local static.
        static const std::map<ConceptualAbstraction, std::string>& ElementNames()
        {
            static const std::map<ConceptualAbstraction, std::string> elementNames{
                {ConceptualAbstraction::Actions, "Action"},
                {ConceptualAbstraction::Considerations, "Consideration"},
                {ConceptualAbstraction::Options, "Option"},
                {ConceptualAbstraction::Reasoners, "Reasoner"},
                {ConceptualAbstraction::Regions, "Region"},
                {ConceptualAbstraction::Targets, "Target"},
                {ConceptualAbstraction::WeightFunctions, "WeightFunction"},
            };
            return elementNames;
        }

        /// <summary>The TryCreate of each abstraction's factory, since the generic factories share no building method.</summary>
        // Port: the static readonly field is a function holding the map as a local static, and each creator's out _ is a
        // named local it never reads.
        static const std::map<ConceptualAbstraction, std::function<bool(AiCreationData&)>>& Creators()
        {
            static const std::map<ConceptualAbstraction, std::function<bool(AiCreationData&)>> creators{
                {ConceptualAbstraction::Actions,
                 [](AiCreationData& creationData)
                 {
                     std::unique_ptr<ActionBase> discarded;
                     return creationData.GetFactories().GetActions().TryCreate(creationData, discarded);
                 }},
                {ConceptualAbstraction::Considerations,
                 [](AiCreationData& creationData)
                 {
                     std::unique_ptr<ConsiderationBase> discarded;
                     return creationData.GetFactories().GetConsiderations().TryCreate(creationData, discarded);
                 }},
                {ConceptualAbstraction::Options,
                 [](AiCreationData& creationData)
                 {
                     std::unique_ptr<OptionBase> discarded;
                     return creationData.GetFactories().GetOptions().TryCreate(creationData, discarded);
                 }},
                {ConceptualAbstraction::Reasoners,
                 [](AiCreationData& creationData)
                 {
                     std::unique_ptr<ReasonerBase> discarded;
                     return creationData.GetFactories().GetReasoners().TryCreate(creationData, discarded);
                 }},
                {ConceptualAbstraction::Regions,
                 [](AiCreationData& creationData)
                 {
                     std::unique_ptr<RegionBase> discarded;
                     return creationData.GetFactories().GetRegions().TryCreate(creationData, discarded);
                 }},
                {ConceptualAbstraction::Targets,
                 [](AiCreationData& creationData)
                 {
                     std::unique_ptr<TargetBase> discarded;
                     return creationData.GetFactories().GetTargets().TryCreate(creationData, discarded);
                 }},
                {ConceptualAbstraction::WeightFunctions,
                 [](AiCreationData& creationData)
                 {
                     std::unique_ptr<WeightFunctionBase> discarded;
                     return creationData.GetFactories().GetWeightFunctions().TryCreate(creationData, discarded);
                 }},
            };
            return creators;
        }

        /// <summary>A target written as a region's OriginTarget child, which loads with no Self.</summary>
        static constexpr std::string_view OriginTargetChild = "    <OriginTarget Type=\"Position\" Position=\"(0, 0, 0)\"/>\n";

        /// <summary>The three corners of the smallest loadable footprint, written as Corner children.</summary>
        static constexpr std::string_view FootprintCorners = "    <Corner Position=\"(0, 0)\"/>\n"
                                                             "    <Corner Position=\"(10, 0)\"/>\n"
                                                             "    <Corner Position=\"(0, 10)\"/>\n";

        /// <summary>The six planes of a box reaching 1 from its middle each way, the hull the sweeps load.</summary>
        static constexpr std::string_view HullPlanes = "    <Plane Normal=\"(1, 0, 0)\" Distance=\"1\"/>\n"
                                                       "    <Plane Normal=\"(-1, 0, 0)\" Distance=\"1\"/>\n"
                                                       "    <Plane Normal=\"(0, 1, 0)\" Distance=\"1\"/>\n"
                                                       "    <Plane Normal=\"(0, -1, 0)\" Distance=\"1\"/>\n"
                                                       "    <Plane Normal=\"(0, 0, 1)\" Distance=\"1\"/>\n"
                                                       "    <Plane Normal=\"(0, 0, -1)\" Distance=\"1\"/>\n";

        /// <summary>
        ///     Each built-in region with the attributes and children of an element that loads it, and the type it builds,
        ///     which the sweeps over the regions load.
        /// </summary>
        // Port: the static readonly field is a function holding the list as a local static.
        static const std::vector<RegionEntry>& BuiltInRegions()
        {
            static const std::vector<RegionEntry> builtInRegions{
                {"Circle", " Origin=\"(0, 0, 0)\" Radius=\"5\"", "", "CircleRegion"},
                {"Rectangle", " Origin=\"(5, 0, 5)\" Extents=\"(5, 5)\"", "", "RectangleRegion"},
                {"Polygon", "", std::string(FootprintCorners), "PolygonRegion"},
                {"Sphere", " Origin=\"(0, 0, 0)\" Radius=\"5\"", "", "SphereRegion"},
                {"Box", " Origin=\"(5, 5, 5)\" Extents=\"(5, 5, 5)\"", "", "BoxRegion"},
                {"Cylinder", " Origin=\"(0, 0, 0)\" Radius=\"5\" HalfHeight=\"1.5\"", "", "CylinderRegion"},
                {"Sector", " Angle=\"60\" Range=\"20\" HalfHeight=\"1.5\"", "", "SectorRegion"},
                {"Capsule", " Origin=\"(0, 0, 0)\" Radius=\"2\" HalfHeight=\"5\"", "", "CapsuleRegion"},
                {"ExtrudedPolygon", " HalfHeight=\"1.5\"", std::string(FootprintCorners), "ExtrudedPolygonRegion"},
                {"ConvexHull", "", std::string(HullPlanes), "ConvexHullRegion"},
            };
            return builtInRegions;
        }

        std::unique_ptr<RecordingLogSink> _logSink;

        // Port only: the property of the set that the name of an abstraction names, or null when no property has that
        // name, which the C# finds by reflection with typeof(FactorySet).GetProperty. C++ has no reflection, so the
        // properties are listed here by name.
        static IComponentFactory* PropertyOf(FactorySet& factories, std::string_view name)
        {
            if (name == "Actions")
            {
                return &factories.GetActions();
            }

            if (name == "Considerations")
            {
                return &factories.GetConsiderations();
            }

            if (name == "Options")
            {
                return &factories.GetOptions();
            }

            if (name == "Reasoners")
            {
                return &factories.GetReasoners();
            }

            if (name == "Regions")
            {
                return &factories.GetRegions();
            }

            if (name == "Targets")
            {
                return &factories.GetTargets();
            }

            if (name == "WeightFunctions")
            {
                return &factories.GetWeightFunctions();
            }

            return nullptr;
        }

        /// <summary>Every registered type of every abstraction of a fresh set, as the abstraction and the type's spelling.</summary>
        // Port: the C# yields each pair, and the C++ hands back the whole list.
        static std::vector<std::pair<ConceptualAbstraction, std::string>> EveryRegisteredType()
        {
            std::vector<std::pair<ConceptualAbstraction, std::string>> registeredTypes;
            FactorySet factories;

            for (ConceptualAbstraction abstraction : GetEnumValues(DescribeEnumeration(ConceptualAbstraction{})))
            {
                for (const std::string& typeName : factories.Factory(abstraction).GetTypeSpellings())
                {
                    registeredTypes.emplace_back(abstraction, typeName);
                }
            }

            return registeredTypes;
        }

        /// <summary>Asserts that each catalog entry reports the first required attribute its snippet leaves out.</summary>
        static void AssertMissingAttributeRefused(
            const std::string& elementName,
            const std::vector<MissingAttributeEntry>& catalog,
            const std::function<bool(AiCreationData&)>& create)
        {
            for (const auto& [typeName, extraAttributes, missingAttribute] : catalog)
            {
                std::string snippet = "<" + elementName + " Type=\"" + typeName + "\"" + extraAttributes + "/>";
                RecordingLogSink logSink;
                // Port: the parsed snippet holds the root and the factories the creation data points at, here and below.
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, logSink);
                AiCreationData& creationData = parsed.CreationData;

                CHECK_MESSAGE(create(creationData) == false, typeName);
                CHECK_MESSAGE((logSink.GetEntries() ==
                               StringList{
                                   "Error guard.xml Line 1, the " + elementName + " element has no " + missingAttribute +
                                       " attribute",
                                   "Error guard.xml Line 1, the " + elementName + " element's type " + typeName +
                                       " failed to initialize",
                               }),
                              (typeName + " " + missingAttribute));
            }
        }

        /// <summary>
        ///     The given texts as the names a factory lists, so an expected order compares by identity rather than by
        ///     spelling.
        /// </summary>
        static std::vector<AiString> Names(std::initializer_list<std::string_view> texts)
        {
            std::vector<AiString> names(texts.size());

            for (std::size_t index = 0; index < texts.size(); index++)
            {
                names[index] = texts.begin()[index];
            }

            return names;
        }

        /// <summary>Builds the smallest loadable snippet for a Subreasoner action.</summary>
        static std::string SubreasonerSnippet()
        {
            return "<Action Type=\"Subreasoner\" Name=\"Investigate\">\n"
                   "    <Reasoner Type=\"Sequence\"/>\n"
                   "</Action>";
        }

        /// <summary>Builds the smallest loadable snippet for a Distance consideration.</summary>
        static std::string DistanceSnippet()
        {
            return "<Consideration Type=\"Distance\">\n"
                   "    <From Type=\"Position\" Position=\"(0, 0, 0)\"/>\n"
                   "    <To Type=\"Position\" Position=\"(0, 0, 10)\"/>\n"
                   "    <WeightFunction Type=\"Constant\"/>\n"
                   "</Consideration>";
        }

        /// <summary>
        ///     Loads each region with an OriginTarget child written before or after its own children, as given, and asserts
        ///     that it holds the target, the hull its six planes and each footprint its three corners, with nothing reported.
        /// </summary>
        static void AssertEachLoadsItsOriginTarget(
            const std::vector<RegionEntry>& regions,
            std::string_view childFirst,
            std::string_view childLast)
        {
            for (const auto& [typeName, attributes, ownChildren, componentType] : regions)
            {
                std::string snippet =
                    RegionSnippet(typeName, attributes, std::string(childFirst) + ownChildren + std::string(childLast));
                RecordingLogSink logSink;
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, logSink);
                AiCreationData& creationData = parsed.CreationData;

                // Port: the region the C# declares inside the call as out RegionBase? region is a named local.
                std::unique_ptr<RegionBase> region;
                bool created = creationData.GetFactories().GetRegions().TryCreate(creationData, region);

                CHECK_MESSAGE(created == true, typeName);
                CHECK_MESSAGE((region != nullptr && region->GetOriginTarget() != nullptr &&
                               region->GetOriginTarget()->GetTypeName() == "PositionTarget"),
                              typeName);

                // Port: the type test region is ConvexHullRegion hull asks the type name the region gives, and the cast is
                // a static_cast. The type test region is PolygonRegionBase footprint, which any derived region passes,
                // asks the port-only AsPolygonRegionBase.
                if (region != nullptr && region->GetTypeName() == "ConvexHullRegion")
                {
                    auto* hull = static_cast<ConvexHullRegion*>(region.get());
                    CHECK_MESSAGE(hull->GetLocalPlanes().size() == 6, typeName);
                }

                if (const PolygonRegionBase* footprint = region != nullptr ? region->AsPolygonRegionBase() : nullptr)
                {
                    CHECK_MESSAGE(footprint->GetCorners().size() == 3, typeName);
                }

                CHECK_MESSAGE(logSink.GetEntries().empty(), typeName);
                static_cast<void>(componentType);
            }
        }

        /// <summary>Builds a Region element of the given type, holding the given children, or none when they are empty.</summary>
        static std::string RegionSnippet(const std::string& typeName, const std::string& attributes,
                                         const std::string& children)
        {
            return children.length() == 0
                       ? "<Region Type=\"" + typeName + "\"" + attributes + "/>"
                       : "<Region Type=\"" + typeName + "\"" + attributes + ">\n" + children + "</Region>";
        }

        /// <summary>Builds the smallest loadable snippet for a variable consideration of the given type.</summary>
        static std::string VariableSnippet(const std::string& typeName)
        {
            return "<Consideration Type=\"" + typeName + "\" Variable=\"Anything\">\n"
                   "    <WeightFunction Type=\"Constant\"/>\n"
                   "</Consideration>";
        }
    };

    TEST_SUITE("FactorySetSpec")
    {
        TEST_CASE_FIXTURE(FactorySetSpec, "ListsEachAbstractionsTypesInRegistrationOrder")
        {
            FactorySet factories;

            CHECK(factories.GetActions().GetTypes() == Names({"Pause", "Subreasoner"}));
            CHECK(factories.GetConsiderations().GetTypes() ==
                  Names({"BooleanVariable", "Distance", "EntityExists", "ExecutionHistory", "FloatVariable", "Group",
                         "IntVariable", "StringVariable", "Tuning"}));
            CHECK(factories.GetOptions().GetTypes() == Names({"ConsiderationAndAction"}));
            CHECK(factories.GetReasoners().GetTypes() == Names({"DualUtility", "RuleBased", "Sequence"}));
            CHECK(factories.GetRegions().GetTypes() ==
                  Names({"Box", "Capsule", "Circle", "ConvexHull", "Cylinder", "ExtrudedPolygon", "Polygon", "Rectangle",
                         "Sector", "Sphere"}));
            CHECK(factories.GetTargets().GetTypes() == Names({"ByName", "Position", "Self"}));
            CHECK(factories.GetWeightFunctions().GetTypes() ==
                  Names({"Constant", "Boolean", "String", "FloatSequence", "Curve"}));
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "SpellsEveryBuiltInTypeAsItsRegistrationDoes")
        {
            FactorySet factories;

            CHECK(factories.GetActions().GetTypeSpellings() == StringList{"Pause", "Subreasoner"});
            CHECK(factories.GetConsiderations().GetTypeSpellings() ==
                  StringList{
                      "BooleanVariable", "Distance", "EntityExists", "ExecutionHistory", "FloatVariable", "Group",
                      "IntVariable", "StringVariable", "Tuning",
                  });
            CHECK(factories.GetOptions().GetTypeSpellings() == StringList{"ConsiderationAndAction"});
            CHECK(factories.GetReasoners().GetTypeSpellings() == StringList{"DualUtility", "RuleBased", "Sequence"});
            CHECK(factories.GetRegions().GetTypeSpellings() ==
                  StringList{
                      "Box", "Capsule", "Circle", "ConvexHull", "Cylinder", "ExtrudedPolygon", "Polygon", "Rectangle",
                      "Sector", "Sphere",
                  });
            CHECK(factories.GetTargets().GetTypeSpellings() == StringList{"ByName", "Position", "Self"});
            CHECK(factories.GetWeightFunctions().GetTypeSpellings() ==
                  StringList{"Constant", "Boolean", "String", "FloatSequence", "Curve"});
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "AnswersTheFactoryOfEachConceptualAbstraction")
        {
            FactorySet factories;

            for (ConceptualAbstraction abstraction : GetEnumValues(DescribeEnumeration(ConceptualAbstraction{})))
            {
                // Each value is named for the property that holds its factory, so the property is looked up by the
                // value's name and an abstraction added later is answered or fails here.
                IComponentFactory* property = PropertyOf(factories, ToString(abstraction));

                CHECK_MESSAGE(property != nullptr, (std::string(ToString(abstraction)) + " names no property of the set"));
                CHECK_MESSAGE(&factories.Factory(abstraction) == property,
                              (std::string(ToString(abstraction)) + " is answered with another factory"));
            }
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "ThrowsForAValueNoConceptualAbstractionNames")
        {
            FactorySet factories;

            CHECK_ASSERTS(factories.Factory(static_cast<ConceptualAbstraction>(7)));
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "NamesTheRootElementBrain")
        {
            CHECK(FactorySet::RootName == "Brain");
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "DescribesTheRootAsABrainHoldingOneReasonerAtMost")
        {
            FactorySet factories;

            const ComponentDescription& root = factories.GetRoot();
            const SlotDescription& reasoner = root.GetSlots()[0];

            CHECK_MESSAGE(root.GetAbstraction().has_value() == false, "no factory builds a brain");
            CHECK(root.GetAttributes().empty());
            CHECK(root.GetSlots().size() == 1);
            CHECK(reasoner.GetSpelling() == "Reasoner");
            CHECK(reasoner.GetAbstraction() == ConceptualAbstraction::Reasoners);
            CHECK_MESSAGE(reasoner.GetMinCount() == 0, "a Brain with no Reasoner loads");
            CHECK_MESSAGE(reasoner.GetMaxCount() == 1, "a second Reasoner is refused");
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "BuildsEveryBuiltInWeightFunctionByItsTypeName")
        {
            const std::vector<std::pair<std::string, std::string>> catalog{
                {"Constant", "ConstantWeightFunction"},
                {"Boolean", "BooleanWeightFunction"},
                {"String", "StringWeightFunction"},
                {"FloatSequence", "FloatSequenceWeightFunction"},
                {"Curve", "CurveWeightFunction"},
            };

            for (const auto& [typeName, componentType] : catalog)
            {
                std::string snippet = "<WeightFunction Type=\"" + typeName + "\"/>";
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
                AiCreationData& creationData = parsed.CreationData;

                // Port: the component the C# declares inside the call as out is a named local, and Is.InstanceOf is the
                // type name it gives, here and below.
                std::unique_ptr<WeightFunctionBase> weightFunction;
                bool created = creationData.GetFactories().GetWeightFunctions().TryCreate(creationData, weightFunction);

                CHECK_MESSAGE(created == true, typeName);
                CHECK_MESSAGE((weightFunction != nullptr && weightFunction->GetTypeName() == componentType), typeName);
                CHECK_MESSAGE(_logSink->GetEntries().empty(), typeName);
            }
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "BuildsEveryBuiltInConsiderationByItsTypeName")
        {
            const std::vector<std::tuple<std::string, std::string, std::string>> catalog{
                {"Tuning", "<Consideration Type=\"Tuning\" Addend=\"1\"/>", "TuningConsideration"},
                {"Distance", DistanceSnippet(), "DistanceConsideration"},
                {"BooleanVariable", VariableSnippet("BooleanVariable"), "BooleanVariableConsideration"},
                {"FloatVariable", VariableSnippet("FloatVariable"), "FloatVariableConsideration"},
                {"IntVariable", VariableSnippet("IntVariable"), "IntVariableConsideration"},
                {"StringVariable", VariableSnippet("StringVariable"), "StringVariableConsideration"},
                {"EntityExists", VariableSnippet("EntityExists"), "EntityExistsConsideration"},
                {"ExecutionHistory", "<Consideration Type=\"ExecutionHistory\"/>", "ExecutionHistoryConsideration"},
                {"Group", "<Consideration Type=\"Group\"/>", "GroupConsideration"},
            };

            for (const auto& [typeName, snippet, componentType] : catalog)
            {
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
                AiCreationData& creationData = parsed.CreationData;

                std::unique_ptr<ConsiderationBase> consideration;
                bool created = creationData.GetFactories().GetConsiderations().TryCreate(creationData, consideration);

                CHECK_MESSAGE(created == true, typeName);
                CHECK_MESSAGE((consideration != nullptr && consideration->GetTypeName() == componentType), typeName);
                CHECK_MESSAGE(_logSink->GetEntries().empty(), typeName);
            }
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "BuildsEveryBuiltInTargetByItsTypeName")
        {
            const std::vector<std::tuple<std::string, std::string, std::string>> catalog{
                {"Position", "<Target Type=\"Position\" Position=\"(0, 0, 0)\"/>", "PositionTarget"},
                {"Self", "<Target Type=\"Self\"/>", "SelfTarget"},
                {"ByName", "<Target Type=\"ByName\" List=\"Contacts\" Entity=\"Officer\"/>", "ByNameTarget"},
            };

            for (const auto& [typeName, snippet, componentType] : catalog)
            {
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
                AiCreationData& creationData = parsed.CreationData;

                std::unique_ptr<TargetBase> target;
                bool created = creationData.GetFactories().GetTargets().TryCreate(creationData, target);

                CHECK_MESSAGE(created == true, typeName);
                CHECK_MESSAGE((target != nullptr && target->GetTypeName() == componentType), typeName);
                CHECK_MESSAGE(_logSink->GetEntries().empty(), typeName);
            }
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "BuildsEveryBuiltInRegionByItsTypeName")
        {
            for (const auto& [typeName, attributes, ownChildren, componentType] : BuiltInRegions())
            {
                std::string snippet = RegionSnippet(typeName, attributes, ownChildren);
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
                AiCreationData& creationData = parsed.CreationData;

                std::unique_ptr<RegionBase> region;
                bool created = creationData.GetFactories().GetRegions().TryCreate(creationData, region);

                CHECK_MESSAGE(created == true, typeName);
                CHECK_MESSAGE((region != nullptr && region->GetTypeName() == componentType), typeName);
                CHECK_MESSAGE(_logSink->GetEntries().empty(), typeName);
            }
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "LoadsAnOriginTargetOnEveryRegion")
        {
            // The target is written first, so a reader of the shape's own children that stops at the first child that is
            // not its own reads none of them.
            AssertEachLoadsItsOriginTarget(BuiltInRegions(), OriginTargetChild, "");
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "LoadsAnOriginTargetWrittenAfterTheShapesOwnChildren")
        {
            // The tool adds a child after the others, so a target added to a hull or a footprint that has its planes or
            // corners is saved after them. A reader that looks only at the first child for the target finds none.
            // Port: Where is a copy of the entries whose own children are not empty.
            std::vector<RegionEntry> withOwnChildren;

            for (const RegionEntry& region : BuiltInRegions())
            {
                if (std::get<2>(region).length() > 0)
                {
                    withOwnChildren.push_back(region);
                }
            }

            AssertEachLoadsItsOriginTarget(withOwnChildren, "", OriginTargetChild);
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "RefusesAZeroScaleOnEveryRegion")
        {
            // The zero is the last component, so a refusal that tests the first two alone lets every shape through.
            for (const auto& [typeName, attributes, ownChildren, componentType] : BuiltInRegions())
            {
                std::string snippet = RegionSnippet(typeName, attributes + " Scale=\"(1, 1, 0)\"", ownChildren);
                RecordingLogSink logSink;
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, logSink);
                AiCreationData& creationData = parsed.CreationData;

                // Port: out _ is a named local the test never reads, here and below.
                std::unique_ptr<RegionBase> discarded;

                CHECK_MESSAGE(creationData.GetFactories().GetRegions().TryCreate(creationData, discarded) == false,
                              typeName);
                CHECK_MESSAGE((logSink.GetEntries() ==
                               StringList{
                                   "Error guard.xml Line 1, the Region element's Scale attribute has a zero component, which leaves the shape containing nothing",
                                   "Error guard.xml Line 1, the Region element's type " + typeName +
                                       " failed to initialize",
                               }),
                              typeName);
                static_cast<void>(componentType);
            }
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "BuildsEveryBuiltInActionByItsTypeName")
        {
            const std::vector<std::tuple<std::string, std::string, std::string>> catalog{
                {"Pause", "<Action Type=\"Pause\" Name=\"Wait\" Duration=\"2\"/>", "PauseAction"},
                {"Subreasoner", SubreasonerSnippet(), "SubreasonerAction"},
            };

            for (const auto& [typeName, snippet, componentType] : catalog)
            {
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
                AiCreationData& creationData = parsed.CreationData;

                std::unique_ptr<ActionBase> action;
                bool created = creationData.GetFactories().GetActions().TryCreate(creationData, action);

                CHECK_MESSAGE(created == true, typeName);
                CHECK_MESSAGE((action != nullptr && action->GetTypeName() == componentType), typeName);
                CHECK_MESSAGE(_logSink->GetEntries().empty(), typeName);
            }
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "BuildsTheBuiltInOptionByItsTypeName")
        {
            const std::string_view snippet = "<Option Type=\"ConsiderationAndAction\" Name=\"Idle\"/>";
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            std::unique_ptr<OptionBase> option;
            bool created = creationData.GetFactories().GetOptions().TryCreate(creationData, option);

            CHECK(created == true);
            CHECK((option != nullptr && option->GetTypeName() == "ConsiderationAndActionOption"));
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "BuildsEveryBuiltInReasonerByItsTypeName")
        {
            const std::vector<std::pair<std::string, std::string>> catalog{
                {"RuleBased", "RuleBasedReasoner"},
                {"DualUtility", "DualUtilityReasoner"},
                {"Sequence", "SequenceReasoner"},
            };

            for (const auto& [typeName, componentType] : catalog)
            {
                std::string snippet = "<Reasoner Type=\"" + typeName + "\"/>";
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
                AiCreationData& creationData = parsed.CreationData;

                std::unique_ptr<ReasonerBase> reasoner;
                bool created = creationData.GetFactories().GetReasoners().TryCreate(creationData, reasoner);

                CHECK_MESSAGE(created == true, typeName);
                CHECK_MESSAGE((reasoner != nullptr && reasoner->GetTypeName() == componentType), typeName);
                CHECK_MESSAGE(_logSink->GetEntries().empty(), typeName);
            }
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "RefusesAnUndescribedAttributeOnEveryRegisteredType")
        {
            // The check runs before Init, so the snippet writes none of the attributes a type requires and is still
            // refused for the one it does not describe.
            int swept = 0;

            for (const auto& [abstraction, typeName] : EveryRegisteredType())
            {
                const std::string& elementName = ElementNames().at(abstraction);
                std::string snippet = "<" + elementName + " Type=\"" + typeName + "\" Ranck=\"1\"/>";
                RecordingLogSink logSink;
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, logSink);
                AiCreationData& creationData = parsed.CreationData;

                CHECK_MESSAGE(Creators().at(abstraction)(creationData) == false, typeName);
                CHECK_MESSAGE((logSink.GetEntries() ==
                               StringList{
                                   "Error guard.xml Line 1, the " + elementName + " element does not take the Ranck attribute",
                               }),
                              typeName);
                swept++;
            }

            CHECK(swept == BuiltInTypeCount);
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "RefusesAJunkChildInEveryRegisteredType")
        {
            int swept = 0;

            for (const auto& [abstraction, typeName] : EveryRegisteredType())
            {
                const std::string& elementName = ElementNames().at(abstraction);
                std::string snippet = "<" + elementName + " Type=\"" + typeName + "\">\n"
                                      "    <Junk/>\n"
                                      "</" + elementName + ">";
                RecordingLogSink logSink;
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, logSink);
                AiCreationData& creationData = parsed.CreationData;

                CHECK_MESSAGE(Creators().at(abstraction)(creationData) == false, typeName);
                CHECK_MESSAGE((logSink.GetEntries() ==
                               StringList{
                                   "Error guard.xml Line 2, the " + elementName + " element does not take Junk elements",
                               }),
                              typeName);
                swept++;
            }

            CHECK(swept == BuiltInTypeCount);
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "RefusesASecondChildInEverySlotThatTakesOne")
        {
            // The check refuses the second child before any child is built, so a bare child element with no Type is
            // enough to fill a slot of an abstraction as well as an inline one.
            FactorySet factories;
            int swept = 0;

            for (const auto& [abstraction, typeName] : EveryRegisteredType())
            {
                // Port only: the local the C# declares inside the call as out ComponentDescription? description.
                const ComponentDescription* description = nullptr;
                factories.Factory(abstraction).TryGetDescription(typeName, description);

                // Port only: C#'s description! throws when the lookup fails, which ends the test inside Assert.Multiple.
                REQUIRE(description != nullptr);

                for (const SlotDescription& slot : description->GetSlots())
                {
                    if (slot.GetMaxCount() != 1)
                    {
                        continue;
                    }

                    const std::string& elementName = ElementNames().at(abstraction);
                    std::string snippet = "<" + elementName + " Type=\"" + typeName + "\">\n"
                                          "    <" + slot.GetSpelling() + "/>\n"
                                          "    <" + slot.GetSpelling() + "/>\n"
                                          "</" + elementName + ">";
                    RecordingLogSink logSink;
                    LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, logSink);
                    AiCreationData& creationData = parsed.CreationData;
                    std::string subject = typeName + " " + slot.GetSpelling();

                    CHECK_MESSAGE(Creators().at(abstraction)(creationData) == false, subject);
                    CHECK_MESSAGE((logSink.GetEntries() ==
                                   StringList{
                                       "Error guard.xml Line 3, the " + elementName + " element takes only one " +
                                           slot.GetSpelling() + " element",
                                   }),
                                  subject);
                    swept++;
                }
            }

            CHECK_MESSAGE(swept > 0, "the shipped descriptions carry slots that take one child");
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "RefusesAMissingRequiredAttributeInEveryRegion")
        {
            // Origin, Rotation, Scale and the two flags are optional on every shape, so none of them is the attribute a
            // bare element is refused for. The circle, the sphere, the capsule and the cylinder name Radius, and the
            // capsule and the cylinder name HalfHeight once given a Radius. The extruded polygon names HalfHeight, the
            // box and the rectangle name Extents, and the sector names Angle, then Range once given an Angle, then
            // HalfHeight.
            AssertMissingAttributeRefused("Region",
                                          {
                                              {"Box", "", "Extents"},
                                              {"Capsule", "", "Radius"},
                                              {"Capsule", " Radius=\"2\"", "HalfHeight"},
                                              {"Circle", "", "Radius"},
                                              {"Cylinder", "", "Radius"},
                                              {"Cylinder", " Radius=\"5\"", "HalfHeight"},
                                              {"ExtrudedPolygon", "", "HalfHeight"},
                                              {"Rectangle", "", "Extents"},
                                              {"Sector", "", "Angle"},
                                              {"Sector", " Angle=\"60\"", "Range"},
                                              {"Sector", " Angle=\"60\" Range=\"20\"", "HalfHeight"},
                                              {"Sphere", "", "Radius"},
                                          },
                                          [](AiCreationData& creationData)
                                          {
                                              // Port: out _ is a named local the creation never reads, here and below.
                                              std::unique_ptr<RegionBase> discarded;
                                              return creationData.GetFactories().GetRegions().TryCreate(creationData,
                                                                                                        discarded);
                                          });
        }

        TEST_CASE_FIXTURE(FactorySetSpec, "RefusesAMissingRequiredAttributeInTargetsActionsAndTheOption")
        {
            AssertMissingAttributeRefused("Target", {{"Position", "", "Position"}, {"ByName", " List=\"Contacts\"", "Entity"}},
                                          [](AiCreationData& creationData)
                                          {
                                              std::unique_ptr<TargetBase> discarded;
                                              return creationData.GetFactories().GetTargets().TryCreate(creationData,
                                                                                                        discarded);
                                          });

            AssertMissingAttributeRefused("Action", {{"Pause", "", "Name"}, {"Pause", " Name=\"Wait\"", "Duration"}},
                                          [](AiCreationData& creationData)
                                          {
                                              std::unique_ptr<ActionBase> discarded;
                                              return creationData.GetFactories().GetActions().TryCreate(creationData,
                                                                                                        discarded);
                                          });

            AssertMissingAttributeRefused("Option", {{"ConsiderationAndAction", "", "Name"}},
                                          [](AiCreationData& creationData)
                                          {
                                              std::unique_ptr<OptionBase> discarded;
                                              return creationData.GetFactories().GetOptions().TryCreate(creationData,
                                                                                                        discarded);
                                          });
        }
    }
}
