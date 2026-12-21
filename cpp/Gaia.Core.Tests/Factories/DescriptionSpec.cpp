#include <doctest.h>

#include <Actions/SubreasonerAction.h>
#include <Actions/SubreasonerCompletion.h>
#include <Blackboards/BrainBlackboard.h>
#include <Blackboards/WorldBlackboard.h>
#include <Considerations/BooleanOperator.h>
#include <Considerations/DistanceConsideration.h>
#include <Considerations/ExecutionHistoryConsideration.h>
#include <Considerations/GroupConsideration.h>
#include <Considerations/RankOperator.h>
#include <Considerations/TuningConsideration.h>
#include <Curves/Curve.h>
#include <DataStores/DataStoreValueType.h>
#include <Factories/AiCreationData.h>
#include <Factories/AttributeDescription.h>
#include <Factories/AttributeKind.h>
#include <Factories/ComponentDescription.h>
#include <Factories/ConceptualAbstraction.h>
#include <Factories/FactorySet.h>
#include <Factories/IComponentFactory.h>
#include <Factories/SlotDescription.h>
#include <Helpers/IntegrationFiles.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/RecordAction.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Porting/EnumerationNames.h>
#include <Reasoners/DualUtilityReasoner.h>
#include <Regions/BoxRegion.h>
#include <Regions/CapsuleRegion.h>
#include <Regions/CircleRegion.h>
#include <Regions/ConvexHullRegion.h>
#include <Regions/CylinderRegion.h>
#include <Regions/ExtrudedPolygonRegion.h>
#include <Regions/PolygonRegion.h>
#include <Regions/RectangleRegion.h>
#include <Regions/RegionBase.h>
#include <Regions/SphereRegion.h>
#include <Services/Random/FixedRandomSource.h>
#include <Spatial/Rotation.h>
#include <Spatial/Vector2.h>
#include <Spatial/Vector3.h>
#include <Specifications/SpecificationNode.h>
#include <Specifications/XmlSpecificationReader.h>
#include <Strings/AiString.h>
#include <Targets/ByNameTarget.h>
#include <WeightFunctions/ConstantWeightFunction.h>
#include <WeightFunctions/CurveWeightFunction.h>
#include <WeightFunctions/FloatSequenceWeightFunction.h>
#include <WeightFunctions/WeightValues.h>

#include <algorithm>
#include <functional>
#include <iterator>
#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <variant>
#include <vector>

namespace Gaia::Core::Tests::Factories
{
    using Gaia::Core::Actions::SubreasonerAction;
    using Gaia::Core::Actions::SubreasonerCompletion;
    using Gaia::Core::Blackboards::BrainBlackboard;
    using Gaia::Core::Blackboards::WorldBlackboard;
    using Gaia::Core::Considerations::DistanceConsideration;
    using Gaia::Core::Considerations::ExecutionHistoryConsideration;
    using Gaia::Core::Considerations::GroupConsideration;
    using Gaia::Core::Considerations::TuningConsideration;
    using Gaia::Core::DataStores::DataStoreValueType;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Factories::AttributeDescription;
    using Gaia::Core::Factories::AttributeKind;
    using Gaia::Core::Factories::ComponentDescription;
    using Gaia::Core::Factories::ConceptualAbstraction;
    using Gaia::Core::Factories::FactorySet;
    using Gaia::Core::Factories::IComponentFactory;
    using Gaia::Core::Factories::SlotDescription;
    using Gaia::Core::Reasoners::DualUtilityReasoner;
    using Gaia::Core::Regions::BoxRegion;
    using Gaia::Core::Regions::CapsuleRegion;
    using Gaia::Core::Regions::CircleRegion;
    using Gaia::Core::Regions::ConvexHullRegion;
    using Gaia::Core::Regions::CylinderRegion;
    using Gaia::Core::Regions::ExtrudedPolygonRegion;
    using Gaia::Core::Regions::PolygonRegion;
    using Gaia::Core::Regions::RectangleRegion;
    using Gaia::Core::Regions::RegionBase;
    using Gaia::Core::Regions::SphereRegion;
    using Gaia::Core::Services::Random::FixedRandomSource;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Vector2;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Specifications::SpecificationNode;
    using Gaia::Core::Specifications::XmlSpecificationReader;
    using Gaia::Core::Strings::AiString;
    using Gaia::Core::Targets::ByNameTarget;
    using Gaia::Core::WeightFunctions::ConstantWeightFunction;
    using Gaia::Core::WeightFunctions::CurveWeightFunction;
    using Gaia::Core::WeightFunctions::FloatSequenceWeightFunction;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::IntegrationFiles;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordAction;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;

    /// <summary>
    ///     Covers the component descriptions. Every registered type has one, the shipped configurations carry nothing a
    ///     description does not name, a sample of the names a base reads on a component's behalf is described, and the tests
    ///     besides these assert what a description says about a name, its kind, its choices, its default, the count a slot
    ///     takes and what fills it.
    /// </summary>
    /// <remarks>
    ///     A name a component reads for itself is an <see cref="AttributeDescription" /> or
    ///     <see cref="SlotDescription" /> field made through the component's own <see cref="DescriptionBuilder" />, which
    ///     records each field as it hands it back, or one of the fields WeightValues makes and lists, which
    ///     TuningConsideration and ConstantWeightFunction read through WeightValues.TryRead, so that name is in the
    ///     description without a test asserting it. A name a base reads on the component's behalf is in the description
    ///     because the component started from the builder the base hands out or wrote an Add, so a test asserts it for a
    ///     sample of them, every action's Name, every reasoner's Option, every variable consideration's Store, and the region
    ///     base's attributes and target slot and the footprint base's Corner slot on the polygon. Every other test, apart from
    ///     the two walks over the registered types and the shipped configurations, asserts what a description says about a
    ///     name, the order of the attributes, the kind an attribute is read as, its choices and its default, and the count a
    ///     slot takes and what fills it.
    /// </remarks>
    class DescriptionSpec
    {
    public:
        DescriptionSpec()
        {
            BuildSet();
        }

        void BuildSet()
        {
            _factories = std::make_unique<FactorySet>();
        }

    protected:
        // Port only: what the C# boxes as object, the value a loaded component holds for an attribute and the value its
        // default reads as, of whichever type the attribute's kind reads. NUnit's Is.EqualTo on two boxed numbers compares
        // them by value across numeric types and counts NaN equal to NaN. The variant asks for the same type and compares
        // with ==, which is as strict or stricter, and both sides of every row read the same type.
        using DefaultValue = std::variant<int, float, Vector3, Rotation, bool, std::string>;

        // Port only: an entry of BareRegions, the C# tuple (string type, Func<RegionBase> create, string snippet).
        using BareRegionEntry = std::tuple<std::string, std::function<std::unique_ptr<RegionBase>()>, std::string>;

        /// <summary>
        ///     Every conceptual abstraction, read from the enumeration itself, so that a walk reaches every factory on the
        ///     set and an abstraction added later is walked without this spec naming it.
        /// </summary>
        // Port: the static readonly field is a function holding the list as a local static, and Enum.GetValues is
        // Porting::GetEnumValues over the enum's table, in the order .NET gives.
        static const std::vector<ConceptualAbstraction>& Abstractions()
        {
            static const std::vector<ConceptualAbstraction> abstractions =
                Gaia::Core::Porting::GetEnumValues(DescribeEnumeration(ConceptualAbstraction()));
            return abstractions;
        }

        // Port only: the list the Record actions of NamesEveryAttributeTheShippedConfigurationsCarry would write to,
        // declared before the set whose creator refers to it.
        StringList _recordLog;

        std::unique_ptr<FactorySet> _factories;

        // Port only: the sink and the parsed snippet of each AssertAssignsItsDefault call, kept until the fixture ends,
        // since the component the test keeps may go on pointing at the sink and at the data's default sources.
        std::vector<std::unique_ptr<RecordingLogSink>> _keptLogSinks;
        std::vector<LoadingSpecHelpers::LoadedSnippet> _keptSnippets;

        /// <summary>
        ///     Each built-in region, how to make one and the smallest element that loads it, writing none of the attributes
        ///     its bases read.
        /// </summary>
        // Port: the static readonly field is a function holding the list as a local static.
        static const std::vector<BareRegionEntry>& BareRegions()
        {
            static const std::vector<BareRegionEntry> bareRegions{
                {"Box", []() -> std::unique_ptr<RegionBase> { return std::make_unique<BoxRegion>(); },
                 "<Region Type=\"Box\" Extents=\"(1, 1, 1)\"/>"},
                {"Capsule", []() -> std::unique_ptr<RegionBase> { return std::make_unique<CapsuleRegion>(); },
                 "<Region Type=\"Capsule\" Radius=\"1\" HalfHeight=\"1\"/>"},
                {"Sphere", []() -> std::unique_ptr<RegionBase> { return std::make_unique<SphereRegion>(); },
                 "<Region Type=\"Sphere\" Radius=\"1\"/>"},
                {"ConvexHull", []() -> std::unique_ptr<RegionBase> { return std::make_unique<ConvexHullRegion>(); },
                 "<Region Type=\"ConvexHull\">\n"
                 "    <Plane Normal=\"(1, 0, 0)\" Distance=\"1\"/>\n"
                 "    <Plane Normal=\"(0, 1, 0)\" Distance=\"1\"/>\n"
                 "    <Plane Normal=\"(0, 0, 1)\" Distance=\"1\"/>\n"
                 "    <Plane Normal=\"(-1, -1, -1)\" Distance=\"1\"/>\n"
                 "</Region>"},
                {"Circle", []() -> std::unique_ptr<RegionBase> { return std::make_unique<CircleRegion>(); },
                 "<Region Type=\"Circle\" Radius=\"1\"/>"},
                {"Cylinder", []() -> std::unique_ptr<RegionBase> { return std::make_unique<CylinderRegion>(); },
                 "<Region Type=\"Cylinder\" Radius=\"1\" HalfHeight=\"1\"/>"},
                {"Rectangle", []() -> std::unique_ptr<RegionBase> { return std::make_unique<RectangleRegion>(); },
                 "<Region Type=\"Rectangle\" Extents=\"(1, 1)\"/>"},
                {"Polygon", []() -> std::unique_ptr<RegionBase> { return std::make_unique<PolygonRegion>(); },
                 "<Region Type=\"Polygon\">\n"
                 "    <Corner Position=\"(0, 0)\"/>\n"
                 "    <Corner Position=\"(1, 0)\"/>\n"
                 "    <Corner Position=\"(0, 1)\"/>\n"
                 "</Region>"},
                {"ExtrudedPolygon",
                 []() -> std::unique_ptr<RegionBase> { return std::make_unique<ExtrudedPolygonRegion>(); },
                 "<Region Type=\"ExtrudedPolygon\" HalfHeight=\"1\">\n"
                 "    <Corner Position=\"(0, 0)\"/>\n"
                 "    <Corner Position=\"(1, 0)\"/>\n"
                 "    <Corner Position=\"(0, 1)\"/>\n"
                 "</Region>"},
            };
            return bareRegions;
        }

        /// <summary>A distance between two fixed positions, with IgnoreHeight left unwritten.</summary>
        static constexpr std::string_view DistanceSnippet = "<Consideration Type=\"Distance\">\n"
                                                            "    <From Type=\"Position\" Position=\"(0, 0, 0)\"/>\n"
                                                            "    <To Type=\"Position\" Position=\"(0, 0, 10)\"/>\n"
                                                            "    <WeightFunction Type=\"Constant\"/>\n"
                                                            "</Consideration>";

        /// <summary>
        ///     One entry whose threshold rolls between 0 and 100, with RerollOnSelect left unwritten, and an addend of 7 so
        ///     that the entry's values differ from the neutral default.
        /// </summary>
        static constexpr std::string_view RolledEntrySnippet =
            "<WeightFunction Type=\"FloatSequence\">\n"
            "    <Entry ThresholdMin=\"0\" ThresholdMax=\"100\" Addend=\"7\"/>\n"
            "</WeightFunction>";

        /// <summary>A curve of two keyframes with no tangents written, so both tangents take their described defaults.</summary>
        static constexpr std::string_view CurveSnippet = "<WeightFunction Type=\"Curve\">\n"
                                                         "    <AddendCurve>\n"
                                                         "        <Keyframe Input=\"0\" Value=\"0\"/>\n"
                                                         "        <Keyframe Input=\"10\" Value=\"4\"/>\n"
                                                         "    </AddendCurve>\n"
                                                         "</WeightFunction>";

        /// <summary>Asserts, for the node and everything beneath it, that each attribute is one the node's description names.</summary>
        void AssertEveryAttributeIsDescribed(const SpecificationNode& node, const ComponentDescription& description)
        {
            std::string subject = "line " + std::to_string(node.GetLineNumber()) + ", the " + node.GetNameSpelling() +
                                  " element";

            for (const std::string& spelling : node.GetAttributeSpellings())
            {
                CHECK_MESSAGE(AttributeOf(description, spelling) != nullptr,
                              (subject + " carries " + spelling + ", which its description does not name"));
            }

            for (const std::shared_ptr<SpecificationNode>& child : node.GetChildren())
            {
                const SlotDescription* slot = SlotOf(description, child->GetName());

                CHECK_MESSAGE(slot != nullptr,
                              (subject + " holds " + child->GetNameSpelling() + ", which its description has no slot for"));

                if (slot == nullptr)
                {
                    continue;
                }

                const ComponentDescription* childDescription =
                    slot->GetInline() != nullptr ? slot->GetInline()
                                                 : DescriptionOf(slot->GetAbstraction().value(), child->GetType());

                // Port: the C# prints a null abstraction as nothing.
                CHECK_MESSAGE(childDescription != nullptr,
                              ("line " + std::to_string(child->GetLineNumber()) + ", the " + child->GetNameSpelling() +
                               " element's type " + child->GetTypeSpelling() + " is not registered among the " +
                               std::string(slot->GetAbstraction().has_value() ? ToString(*slot->GetAbstraction())
                                                                               : std::string_view())));

                if (childDescription != nullptr)
                {
                    AssertEveryAttributeIsDescribed(*child, *childDescription);
                }
            }
        }

        /// <summary>
        ///     Loads the component from a snippet the attribute is absent from and asserts that what it then holds is the
        ///     description's DefaultText read through the accessor of the attribute's kind.
        /// </summary>
        /// <param name="abstraction">The conceptual abstraction whose factory the type is registered on.</param>
        /// <param name="type">The registered type name whose description carries the attribute.</param>
        /// <param name="spelling">The attribute, which the snippet does not write.</param>
        /// <param name="component">The component the snippet loads into.</param>
        /// <param name="snippet">The configuration to load, writing whatever else the component requires.</param>
        /// <param name="read">What the loaded component holds for the attribute.</param>
        /// <param name="prepare">What to set on the creation data before the load, or null where the defaults serve.</param>
        // Port: read and prepare are std::function, not deduced, so the component's type alone names TComponent.
        template <typename TComponent>
        void AssertAssignsItsDefault(
            ConceptualAbstraction abstraction,
            AiString type,
            std::string_view spelling,
            TComponent& component,
            std::string_view snippet,
            const std::type_identity_t<std::function<DefaultValue(TComponent&)>>& read,
            const std::function<void(AiCreationData&)>& prepare = nullptr)
        {
            const AttributeDescription* described =
                AttributeAnywhere(Required(DescriptionOf(abstraction, type)), spelling);

            CHECK_MESSAGE(described != nullptr, ("the " + type.GetText() + " description names " + std::string(spelling)));

            if (described == nullptr)
            {
                return;
            }

            // Port: the sink and the parsed snippet are the fixture's, which keeps them until it ends. The parsed snippet
            // holds the root and the factories the creation data points at.
            RecordingLogSink& logSink = *_keptLogSinks.emplace_back(std::make_unique<RecordingLogSink>());
            LoadingSpecHelpers::LoadedSnippet& parsed =
                _keptSnippets.emplace_back(LoadingSpecHelpers::ParseForLoad(snippet, logSink));
            AiCreationData& creationData = parsed.CreationData;

            if (prepare != nullptr)
            {
                prepare(creationData);
            }

            CHECK_MESSAGE(component.Init(creationData) == true, ("the " + type.GetText() + " snippet loads"));
            CHECK_MESSAGE(read(component) == ReadDefault(*described),
                          ("the " + type.GetText() + " element's " + std::string(spelling) + " default \"" +
                           described->GetDefaultText().value_or("") + "\" is not what it assigns when " +
                           std::string(spelling) + " is absent"));
        }

        /// <summary>The smallest element that loads the built-in region of the given type, from BareRegions.</summary>
        static std::string BareRegionSnippet(std::string_view type)
        {
            // Port: Single is the one entry of the type, found with std::find_if. REQUIRE stops the test where Single
            // throws, when no entry has the type or a second one has it too.
            const auto& bareRegions = BareRegions();
            auto isOfType = [type](const BareRegionEntry& entry) { return std::get<0>(entry) == type; };
            auto region = std::find_if(bareRegions.begin(), bareRegions.end(), isOfType);

            REQUIRE(region != bareRegions.end());
            REQUIRE(std::find_if(std::next(region), bareRegions.end(), isOfType) == bareRegions.end());

            return std::get<2>(*region);
        }

        /// <summary>Appends every attribute in the description and in the inline descriptions beneath it to the list.</summary>
        // Port: the list holds the address of each attribute, which its description keeps, since a C# list holds the
        // attributes by reference.
        static void CollectAttributes(const ComponentDescription& description,
                                      std::vector<const AttributeDescription*>& attributes)
        {
            for (const AttributeDescription& attribute : description.GetAttributes())
            {
                attributes.push_back(&attribute);
            }

            for (const SlotDescription& slot : description.GetSlots())
            {
                if (slot.GetInline() != nullptr)
                {
                    CollectAttributes(*slot.GetInline(), attributes);
                }
            }
        }

        /// <summary>Puts the attribute's default on a node and reads it back through the accessor of the attribute's kind.</summary>
        static bool ReadsAsItsKind(const AttributeDescription& attribute)
        {
            SpecificationNode probe("Probe");
            probe.SetAttribute(attribute.GetSpelling(), attribute.GetDefaultText().value());

            // Port: the switch expression is a switch statement, each out _ a named local the test never reads.
            switch (attribute.GetKind())
            {
                case AttributeKind::Bool:
                {
                    bool discarded = false;
                    return probe.ReadBool(attribute.GetName(), discarded);
                }
                case AttributeKind::Int:
                {
                    int discarded = 0;
                    return probe.ReadInt(attribute.GetName(), discarded);
                }
                case AttributeKind::Float:
                {
                    float discarded = 0.0f;
                    return probe.ReadFloat(attribute.GetName(), discarded);
                }
                case AttributeKind::Vector2:
                {
                    Vector2 discarded;
                    return probe.ReadVector2(attribute.GetName(), discarded);
                }
                case AttributeKind::Vector3:
                {
                    Vector3 discarded;
                    return probe.ReadVector3(attribute.GetName(), discarded);
                }
                case AttributeKind::Rotation:
                {
                    Rotation discarded;
                    return probe.ReadRotation(attribute.GetName(), discarded);
                }
                case AttributeKind::Enumeration:
                {
                    const std::vector<std::string>& choices = attribute.GetChoices().value();
                    return std::find(choices.begin(), choices.end(), attribute.GetDefaultText().value()) != choices.end();
                }
                default:
                {
                    std::string discarded;
                    return probe.ReadString(attribute.GetName(), discarded);
                }
            }
        }

        /// <summary>The attribute's default as the value the accessor of its kind reads from that text.</summary>
        static DefaultValue ReadDefault(const AttributeDescription& attribute)
        {
            SpecificationNode probe("Probe");
            probe.SetAttribute(attribute.GetSpelling(), attribute.GetDefaultText().value());

            switch (attribute.GetKind())
            {
                case AttributeKind::Int:
                {
                    // Port only: the local the C# declares inside the call as out int whole, here and below.
                    int whole = 0;
                    probe.ReadInt(attribute.GetName(), whole);

                    return whole;
                }
                case AttributeKind::Float:
                {
                    float number = 0.0f;
                    probe.ReadFloat(attribute.GetName(), number);

                    return number;
                }
                case AttributeKind::Vector3:
                {
                    Vector3 position;
                    probe.ReadVector3(attribute.GetName(), position);

                    return position;
                }
                case AttributeKind::Rotation:
                {
                    Rotation rotation;
                    probe.ReadRotation(attribute.GetName(), rotation);

                    return rotation;
                }
                case AttributeKind::Bool:
                {
                    bool flag = false;
                    probe.ReadBool(attribute.GetName(), flag);

                    return flag;
                }
                case AttributeKind::String:
                {
                    std::string text;
                    probe.ReadString(attribute.GetName(), text);

                    return text;
                }
                case AttributeKind::Enumeration:
                    return attribute.GetDefaultText().value();
                default:
                    FAIL_CHECK(attribute.GetSpelling() << " is a " << ToString(attribute.GetKind())
                                                       << ", whose default this spec does not read");

                    return 0.0f;
            }
        }

        /// <summary>
        ///     Asks whether a loaded function's rolled entry takes a fresh threshold when the function is selected, which is
        ///     what RerollOnSelect holds.
        /// </summary>
        /// <remarks>
        ///     The row loads the function over a source fixed at 0, so the entry's threshold sits at its minimum and an input
        ///     of 50 reads the default. A source fixed at 1 then rolls the threshold to the maximum on Select if the entry
        ///     rerolls, and the same input reads the entry's own values.
        /// </remarks>
        static bool RerollsOnSelect(FloatSequenceWeightFunction& loaded)
        {
            // Port: the source the C# makes inline is a named local static, since the function goes on pointing at it
            // after this returns.
            static FixedRandomSource highRoll(1.0f);
            loaded.SetRandomSource(highRoll);
            loaded.Select();

            return loaded.CalculateFloat(50.0f).GetAddend() == 7.0f;
        }

        /// <summary>The description registered under the type name in the abstraction's factory, or null.</summary>
        const ComponentDescription* DescriptionOf(ConceptualAbstraction abstraction, AiString type)
        {
            // Port only: the local the C# declares inside the call as out ComponentDescription? description.
            const ComponentDescription* description = nullptr;
            _factories->Factory(abstraction).TryGetDescription(type, description);

            return description;
        }

        /// <summary>The description's attribute of the given name, or null.</summary>
        static const AttributeDescription* AttributeOf(const ComponentDescription& description, AiString name)
        {
            for (const AttributeDescription& attribute : description.GetAttributes())
            {
                if (attribute.GetName() == name)
                {
                    return &attribute;
                }
            }

            return nullptr;
        }

        /// <summary>The attribute of the given name in the description or in an inline description beneath it, or null.</summary>
        static const AttributeDescription* AttributeAnywhere(const ComponentDescription& description, AiString name)
        {
            std::vector<const AttributeDescription*> attributes;
            CollectAttributes(description, attributes);

            for (const AttributeDescription* attribute : attributes)
            {
                if (attribute->GetName() == name)
                {
                    return attribute;
                }
            }

            return nullptr;
        }

        /// <summary>The description's slot of the given name, or null.</summary>
        static const SlotDescription* SlotOf(const ComponentDescription& description, AiString name)
        {
            for (const SlotDescription& slot : description.GetSlots())
            {
                if (slot.GetName() == name)
                {
                    return &slot;
                }
            }

            return nullptr;
        }

        // Port only: Required, the C# ! on a lookup that answers null when it finds nothing. The C# throws a
        // NullReferenceException at the first read through the null, which ends the test, so the C++ ends it with
        // REQUIRE rather than read through null.
        template <typename T>
        static const T& Required(const T* found)
        {
            REQUIRE(found != nullptr);

            return *found;
        }
    };

    TEST_SUITE("DescriptionSpec")
    {
        TEST_CASE_FIXTURE(DescriptionSpec, "DescribesEveryTypeItsFactoriesRegister")
        {
            for (ConceptualAbstraction abstraction : Abstractions())
            {
                IComponentFactory& factory = _factories->Factory(abstraction);

                for (AiString type : factory.GetTypes())
                {
                    std::string subject = std::string(ToString(abstraction)) + " " + type.GetText();

                    // Port only: the local the C# declares inside the call as out ComponentDescription? description.
                    const ComponentDescription* description = nullptr;

                    CHECK_MESSAGE(factory.TryGetDescription(type, description) == true,
                                  (subject + " is registered with no description"));
                    CHECK_MESSAGE((description != nullptr && description->GetAbstraction() == abstraction),
                                  (subject + " is described under another abstraction"));
                    CHECK_MESSAGE((description != nullptr && !description->GetSummary().empty()),
                                  (subject + " is described with no summary"));
                }
            }
        }

        TEST_CASE_FIXTURE(DescriptionSpec, "DescribesTheNameEveryActionReadsAndTheOptionsEveryReasonerReads")
        {
            for (AiString type : _factories->GetActions().GetTypes())
            {
                CHECK_MESSAGE(
                    AttributeOf(Required(DescriptionOf(ConceptualAbstraction::Actions, type)), "Name") != nullptr,
                    ("the " + type.GetText() + " action does not describe the Name its base reads"));
            }

            for (AiString type : _factories->GetReasoners().GetTypes())
            {
                CHECK_MESSAGE(
                    SlotOf(Required(DescriptionOf(ConceptualAbstraction::Reasoners, type)), "Option") != nullptr,
                    ("the " + type.GetText() + " reasoner does not describe the Option children its base reads"));
            }
        }

        TEST_CASE_FIXTURE(DescriptionSpec, "NamesEveryAttributeTheShippedConfigurationsCarry")
        {
            // Port: the [TestCase] rows are a loop over the same rows.
            for (std::string_view fileName : {std::string_view("guard.xml"), std::string_view("sniper.xml")})
            {
                CAPTURE(fileName);

                // Port: the list the C# makes inline for each action is one list the fixture keeps, named here, since the
                // creator refers to it and is never called, and the setup the C# repeats for each row is a fresh set, here
                // as BuildSet.
                BuildSet();
                StringList& log = _recordLog;
                _factories->GetActions().Register(
                    "Record", [&log]() -> std::unique_ptr<Actions::ActionBase> { return std::make_unique<RecordAction>(log); },
                    RecordAction::Description());

                RecordingLogSink logSink;
                XmlSpecificationReader reader(logSink);
                std::string configurationText = IntegrationFiles::ReadAllText(IntegrationFiles::PathOf(fileName));

                // Port only: the local the C# declares inside the call as out SpecificationNode? root.
                std::shared_ptr<SpecificationNode> root;
                REQUIRE(reader.TryRead(configurationText, fileName, root) == true);

                AssertEveryAttributeIsDescribed(*root, _factories->GetRoot());
            }
        }

        TEST_CASE_FIXTURE(DescriptionSpec, "ListsAComponentsAttributesInTheOrderItDeclaredThem")
        {
            const ComponentDescription& sphere = Required(DescriptionOf(ConceptualAbstraction::Regions, "Sphere"));

            // Port: Select is a list of each attribute's spelling, built in a loop.
            StringList spellings;

            for (const AttributeDescription& attribute : sphere.GetAttributes())
            {
                spellings.push_back(attribute.GetSpelling());
            }

            CHECK(spellings == StringList{"Origin", "Rotation", "Scale", "AbsoluteRotation", "AbsoluteScale", "Radius"});
        }

        TEST_CASE_FIXTURE(DescriptionSpec, "CarriesWhatARegionsBasesReadWithoutTheShapeNamingIt")
        {
            const ComponentDescription& polygon = Required(DescriptionOf(ConceptualAbstraction::Regions, "Polygon"));

            // Port: Select is a list of each slot's spelling, built in a loop.
            StringList slotSpellings;

            for (const SlotDescription& slot : polygon.GetSlots())
            {
                slotSpellings.push_back(slot.GetSpelling());
            }

            CHECK_MESSAGE(AttributeOf(polygon, "Origin") != nullptr, "the region base reads Origin");
            CHECK_MESSAGE(AttributeOf(polygon, "Rotation") != nullptr, "the region base reads Rotation");
            CHECK_MESSAGE(AttributeOf(polygon, "Scale") != nullptr, "the region base reads Scale");
            CHECK_MESSAGE(AttributeOf(polygon, "AbsoluteRotation") != nullptr, "the region base reads AbsoluteRotation");
            CHECK_MESSAGE(AttributeOf(polygon, "AbsoluteScale") != nullptr, "the region base reads AbsoluteScale");
            CHECK_MESSAGE(polygon.GetAttributes().size() == 5, "a polygon reads no attribute of its own");
            CHECK_MESSAGE((slotSpellings == StringList{"OriginTarget", "Corner"}),
                          "the region base reads the OriginTarget child and the footprint base the Corner children");
        }

        TEST_CASE_FIXTURE(DescriptionSpec, "DescribesASlotByTheAbstractionThatFillsIt")
        {
            const SlotDescription& consideration =
                Required(SlotOf(Required(DescriptionOf(ConceptualAbstraction::Options, "ConsiderationAndAction")),
                                "Consideration"));

            CHECK(consideration.GetAbstraction() == ConceptualAbstraction::Considerations);
            CHECK(consideration.GetInline() == nullptr);
            CHECK(consideration.GetMinCount() == 0);
            CHECK(consideration.GetMaxCount() == SlotDescription::Unbounded);
        }

        TEST_CASE_FIXTURE(DescriptionSpec, "DescribesAStructuralSlotInline")
        {
            const ComponentDescription& boolean =
                Required(DescriptionOf(ConceptualAbstraction::WeightFunctions, "Boolean"));
            const SlotDescription& trueSlot = Required(SlotOf(boolean, "True"));
            const SlotDescription& falseSlot = Required(SlotOf(boolean, "False"));

            CHECK(trueSlot.GetAbstraction().has_value() == false);
            CHECK(trueSlot.GetInline() == &WeightValues::Description());
            CHECK(falseSlot.GetInline() == &WeightValues::Description());
            CHECK(trueSlot.GetMaxCount() == 1);
            CHECK(falseSlot.GetMaxCount() == 1);
            CHECK_MESSAGE((trueSlot.GetInline() != nullptr && AttributeOf(*trueSlot.GetInline(), "Veto") != nullptr),
                          "the inline element takes the Veto guard.xml writes");
        }

        TEST_CASE_FIXTURE(DescriptionSpec, "ListsAnEnumerationsChoicesFromItsType")
        {
            const AttributeDescription& doneWhen =
                Required(AttributeOf(Required(DescriptionOf(ConceptualAbstraction::Actions, "Subreasoner")),
                                     "DoneWhen"));

            // Port: Enum.GetNames is Porting::GetEnumNames over the enum's table, in the order .NET gives.
            StringList names = Gaia::Core::Porting::GetEnumNames(DescribeEnumeration(SubreasonerCompletion()));

            CHECK(doneWhen.GetKind() == AttributeKind::Enumeration);
            CHECK(doneWhen.GetChoices() == names);
        }

        TEST_CASE_FIXTURE(DescriptionSpec, "ListsTheGroupsBooleanOperatorsWithTheirDefault")
        {
            const AttributeDescription& booleanOperator =
                Required(AttributeOf(Required(DescriptionOf(ConceptualAbstraction::Considerations, "Group")),
                                     "BooleanOperator"));

            CHECK(booleanOperator.GetKind() == AttributeKind::Enumeration);
            CHECK(booleanOperator.GetChoices() == StringList{"And", "Or", "Not"});
            CHECK(booleanOperator.GetDefaultText() == "And");
        }

        TEST_CASE_FIXTURE(DescriptionSpec, "ListsTheGroupsRankOperatorsWithTheirDefault")
        {
            const AttributeDescription& rankOperator =
                Required(AttributeOf(Required(DescriptionOf(ConceptualAbstraction::Considerations, "Group")),
                                     "RankOperator"));

            CHECK(rankOperator.GetKind() == AttributeKind::Enumeration);
            CHECK(rankOperator.GetChoices() == StringList{"Max", "Min", "Sum"});
            CHECK(rankOperator.GetDefaultText() == "Max");
        }

        TEST_CASE_FIXTURE(DescriptionSpec, "CarriesTheKindAVariableIsReadAs")
        {
            const AttributeDescription& floatVariable =
                Required(AttributeOf(Required(DescriptionOf(ConceptualAbstraction::Considerations, "FloatVariable")),
                                     "Variable"));
            const AttributeDescription& entityList =
                Required(AttributeOf(Required(DescriptionOf(ConceptualAbstraction::Considerations, "EntityExists")),
                                     "Variable"));
            const AttributeDescription& byNameList =
                Required(AttributeOf(Required(DescriptionOf(ConceptualAbstraction::Targets, "ByName")), "List"));

            CHECK(floatVariable.GetKind() == AttributeKind::VariableName);
            CHECK(floatVariable.GetVariableKind() == DataStoreValueType::Float);
            CHECK(entityList.GetVariableKind() == DataStoreValueType::EntityList);
            CHECK_MESSAGE(byNameList.GetKind() == AttributeKind::VariableName,
                          "the list a ByName target searches is a stored name, as the list EntityExists reads is");
            CHECK(byNameList.GetVariableKind() == DataStoreValueType::EntityList);
        }

        TEST_CASE_FIXTURE(DescriptionSpec, "ListsBrainAndWorldAsTheStoreChoices")
        {
            const AttributeDescription& store =
                Required(AttributeOf(Required(DescriptionOf(ConceptualAbstraction::Targets, "ByName")), "Store"));

            CHECK(store.GetKind() == AttributeKind::Enumeration);
            CHECK(store.GetChoices() == StringList{"Brain", "World"});
            CHECK(store.GetDefaultText() == "Brain");
        }

        TEST_CASE_FIXTURE(DescriptionSpec, "DescribesTheStoreEveryVariableConsiderationReads")
        {
            // Every variable consideration reads Store through its shared base, which also describes it, so a designer is
            // told of the attribute whichever of the five they write.
            const StringList variableConsiderations{
                "BooleanVariable", "EntityExists", "FloatVariable", "IntVariable", "StringVariable"};

            for (const std::string& typeName : variableConsiderations)
            {
                const AttributeDescription* store =
                    AttributeOf(Required(DescriptionOf(ConceptualAbstraction::Considerations, typeName)), "Store");

                CHECK_MESSAGE(store != nullptr, typeName);
                CHECK_MESSAGE((store != nullptr && store->GetKind() == AttributeKind::Enumeration), typeName);
                CHECK_MESSAGE((store != nullptr && store->GetDefaultText() == "Brain"), typeName);
            }
        }

        TEST_CASE_FIXTURE(DescriptionSpec, "GivesEveryDefaultAsTextTheReaderAccepts")
        {
            std::vector<const AttributeDescription*> attributes;

            for (ConceptualAbstraction abstraction : Abstractions())
            {
                IComponentFactory& factory = _factories->Factory(abstraction);

                for (AiString type : factory.GetTypes())
                {
                    CollectAttributes(Required(DescriptionOf(abstraction, type)), attributes);
                }
            }

            CollectAttributes(_factories->GetRoot(), attributes);

            int defaults = 0;

            for (const AttributeDescription* attribute : attributes)
            {
                if (!attribute->GetDefaultText().has_value())
                {
                    continue;
                }

                defaults++;
                CHECK_MESSAGE(ReadsAsItsKind(*attribute) == true,
                              ("the " + attribute->GetSpelling() + " default \"" + *attribute->GetDefaultText() +
                               "\" does not read as " + std::string(ToString(attribute->GetKind()))));
            }

            CHECK_MESSAGE(defaults > 0, "the shipped descriptions carry defaults");
        }

        TEST_CASE_FIXTURE(DescriptionSpec, "AssignsTheDefaultItDescribesWhenTheAttributeIsAbsent")
        {
            // Port: the source the C# makes inline in the FloatSequence row's preparation is a named local, declared
            // before the components, since the creation data and the function loaded from it point at it.
            FixedRandomSource lowRoll(0.0f);

            ConstantWeightFunction constant;
            TuningConsideration tuning;
            ExecutionHistoryConsideration executionHistory;
            DualUtilityReasoner dualUtility;
            SubreasonerAction subreasoner;
            CurveWeightFunction curve;
            SphereRegion sphere;
            CapsuleRegion capsule;
            CircleRegion circle;
            ByNameTarget byName;
            DistanceConsideration distance;
            FloatSequenceWeightFunction floatSequence;
            GroupConsideration group;

            // Both blackboards are supplied, so the store a component loaded can be matched back to the Store name that
            // picked it.
            BrainBlackboard brainBlackboard;
            WorldBlackboard worldBlackboard;

            // The slope of the CurveSnippet's one segment, which Linear="true" would give the first keyframe's tangent.
            const float linearSlope = 0.4f;

            // Port: each lambda's parameter is the component's type, and hands back what it reads as a DefaultValue, and
            // a component the C# makes inline with new is a std::unique_ptr held for the call.
            AssertAssignsItsDefault(ConceptualAbstraction::WeightFunctions, "Constant", "Addend", constant,
                                    "<WeightFunction Type=\"Constant\"/>",
                                    [](ConstantWeightFunction& loaded) -> DefaultValue
                                    { return loaded.GetWeights().GetAddend(); });
            AssertAssignsItsDefault(ConceptualAbstraction::WeightFunctions, "Constant", "Multiplier", constant,
                                    "<WeightFunction Type=\"Constant\"/>",
                                    [](ConstantWeightFunction& loaded) -> DefaultValue
                                    { return loaded.GetWeights().GetMultiplier(); });
            AssertAssignsItsDefault(ConceptualAbstraction::Considerations, "Tuning", "Addend", tuning,
                                    "<Consideration Type=\"Tuning\"/>",
                                    [](TuningConsideration& loaded) -> DefaultValue
                                    { return loaded.GetWeights().GetAddend(); });
            AssertAssignsItsDefault(ConceptualAbstraction::Considerations, "Tuning", "Multiplier", tuning,
                                    "<Consideration Type=\"Tuning\"/>",
                                    [](TuningConsideration& loaded) -> DefaultValue
                                    { return loaded.GetWeights().GetMultiplier(); });
            AssertAssignsItsDefault(ConceptualAbstraction::Considerations, "ExecutionHistory", "RankRetentionFactor",
                                    executionHistory, "<Consideration Type=\"ExecutionHistory\"/>",
                                    [](ExecutionHistoryConsideration& loaded) -> DefaultValue
                                    { return loaded.GetRankRetentionFactor(); });
            AssertAssignsItsDefault(ConceptualAbstraction::Reasoners, "DualUtility", "WeightScreeningFactor",
                                    dualUtility, "<Reasoner Type=\"DualUtility\"/>",
                                    [](DualUtilityReasoner& loaded) -> DefaultValue
                                    { return loaded.GetWeightScreeningFactor(); });
            AssertAssignsItsDefault(ConceptualAbstraction::Actions, "Subreasoner", "NothingEligibleCycleLimit",
                                    subreasoner,
                                    "<Action Type=\"Subreasoner\" Name=\"Nest\"><Reasoner Type=\"RuleBased\"/></Action>",
                                    [](SubreasonerAction& loaded) -> DefaultValue
                                    { return loaded.GetNothingEligibleCycleLimit(); });
            AssertAssignsItsDefault(ConceptualAbstraction::WeightFunctions, "Curve", "InTangent", curve, CurveSnippet,
                                    [](CurveWeightFunction& loaded) -> DefaultValue
                                    {
                                        REQUIRE((loaded.GetAddendCurve() != nullptr &&
                                                 !loaded.GetAddendCurve()->GetKeyframes().empty()));

                                        return loaded.GetAddendCurve()->GetKeyframes()[0].GetInTangent();
                                    });
            AssertAssignsItsDefault(ConceptualAbstraction::WeightFunctions, "Curve", "OutTangent", curve, CurveSnippet,
                                    [](CurveWeightFunction& loaded) -> DefaultValue
                                    {
                                        REQUIRE((loaded.GetAddendCurve() != nullptr &&
                                                 !loaded.GetAddendCurve()->GetKeyframes().empty()));

                                        return loaded.GetAddendCurve()->GetKeyframes()[0].GetOutTangent();
                                    });
            AssertAssignsItsDefault(ConceptualAbstraction::Regions, "Sphere", "Origin", sphere,
                                    "<Region Type=\"Sphere\" Radius=\"1\"/>",
                                    [](SphereRegion& loaded) -> DefaultValue { return loaded.GetOrigin(); });
            AssertAssignsItsDefault(ConceptualAbstraction::Regions, "Capsule", "Origin", capsule,
                                    "<Region Type=\"Capsule\" Radius=\"1\" HalfHeight=\"1\"/>",
                                    [](CapsuleRegion& loaded) -> DefaultValue { return loaded.GetOrigin(); });
            AssertAssignsItsDefault(ConceptualAbstraction::Regions, "Circle", "Origin", circle,
                                    "<Region Type=\"Circle\" Radius=\"1\"/>",
                                    [](CircleRegion& loaded) -> DefaultValue { return loaded.GetOrigin(); });
            AssertAssignsItsDefault(ConceptualAbstraction::Regions, "Circle", "Rotation", circle,
                                    "<Region Type=\"Circle\" Radius=\"1\"/>",
                                    [](CircleRegion& loaded) -> DefaultValue { return loaded.GetRotation(); });
            AssertAssignsItsDefault(ConceptualAbstraction::Regions, "Box", "Origin", *std::make_unique<BoxRegion>(),
                                    BareRegionSnippet("Box"),
                                    [](BoxRegion& loaded) -> DefaultValue { return loaded.GetOrigin(); });
            AssertAssignsItsDefault(ConceptualAbstraction::Regions, "Box", "Rotation", *std::make_unique<BoxRegion>(),
                                    BareRegionSnippet("Box"),
                                    [](BoxRegion& loaded) -> DefaultValue { return loaded.GetRotation(); });
            AssertAssignsItsDefault(ConceptualAbstraction::Regions, "ConvexHull", "Origin",
                                    *std::make_unique<ConvexHullRegion>(), BareRegionSnippet("ConvexHull"),
                                    [](ConvexHullRegion& loaded) -> DefaultValue { return loaded.GetOrigin(); });
            AssertAssignsItsDefault(ConceptualAbstraction::Regions, "ConvexHull", "Rotation",
                                    *std::make_unique<ConvexHullRegion>(), BareRegionSnippet("ConvexHull"),
                                    [](ConvexHullRegion& loaded) -> DefaultValue { return loaded.GetRotation(); });
            AssertAssignsItsDefault(ConceptualAbstraction::Regions, "Capsule", "Rotation",
                                    *std::make_unique<CapsuleRegion>(), BareRegionSnippet("Capsule"),
                                    [](CapsuleRegion& loaded) -> DefaultValue { return loaded.GetRotation(); });
            AssertAssignsItsDefault(ConceptualAbstraction::Regions, "Sphere", "Rotation",
                                    *std::make_unique<SphereRegion>(), BareRegionSnippet("Sphere"),
                                    [](SphereRegion& loaded) -> DefaultValue { return loaded.GetRotation(); });

            // A new shape already holds (1, 1, 1) and false, so for these three the row holds the default the
            // description states rather than the reads, which have rows of their own.
            for (const auto& [type, create, snippet] : BareRegions())
            {
                AssertAssignsItsDefault(ConceptualAbstraction::Regions, type, "Scale", *create(), BareRegionSnippet(type),
                                        [](RegionBase& loaded) -> DefaultValue { return loaded.GetScale(); });
                AssertAssignsItsDefault(ConceptualAbstraction::Regions, type, "AbsoluteRotation", *create(),
                                        BareRegionSnippet(type),
                                        [](RegionBase& loaded) -> DefaultValue { return loaded.GetAbsoluteRotation(); });
                AssertAssignsItsDefault(ConceptualAbstraction::Regions, type, "AbsoluteScale", *create(),
                                        BareRegionSnippet(type),
                                        [](RegionBase& loaded) -> DefaultValue { return loaded.GetAbsoluteScale(); });
                static_cast<void>(snippet);
            }

            AssertAssignsItsDefault(
                ConceptualAbstraction::Targets, "ByName", "Store", byName,
                "<Target Type=\"ByName\" List=\"Contacts\" Entity=\"Wolf\"/>",
                [&brainBlackboard](ByNameTarget& loaded) -> DefaultValue
                { return std::string(loaded.GetDataStore() == &brainBlackboard ? "Brain" : "World"); },
                [&brainBlackboard, &worldBlackboard](AiCreationData& creationData)
                {
                    creationData.SetBrainBlackboard(&brainBlackboard);
                    creationData.SetWorldBlackboard(&worldBlackboard);
                });
            AssertAssignsItsDefault(ConceptualAbstraction::Actions, "Subreasoner", "DoneWhen", subreasoner,
                                    "<Action Type=\"Subreasoner\" Name=\"Nest\"><Reasoner Type=\"RuleBased\"/></Action>",
                                    [](SubreasonerAction& loaded) -> DefaultValue
                                    { return std::string(ToString(loaded.GetDoneWhen())); });
            AssertAssignsItsDefault(ConceptualAbstraction::Considerations, "Group", "BooleanOperator", group,
                                    "<Consideration Type=\"Group\"/>",
                                    [](GroupConsideration& loaded) -> DefaultValue
                                    { return std::string(ToString(loaded.GetBooleanOperator())); });
            AssertAssignsItsDefault(ConceptualAbstraction::Considerations, "Group", "RankOperator", group,
                                    "<Consideration Type=\"Group\"/>",
                                    [](GroupConsideration& loaded) -> DefaultValue
                                    { return std::string(ToString(loaded.GetRankOperator())); });
            AssertAssignsItsDefault(ConceptualAbstraction::Considerations, "Distance", "IgnoreHeight", distance,
                                    DistanceSnippet,
                                    [](DistanceConsideration& loaded) -> DefaultValue { return loaded.GetIgnoreHeight(); });
            AssertAssignsItsDefault(ConceptualAbstraction::WeightFunctions, "Curve", "Linear", curve, CurveSnippet,
                                    [linearSlope](CurveWeightFunction& loaded) -> DefaultValue
                                    {
                                        REQUIRE((loaded.GetAddendCurve() != nullptr &&
                                                 !loaded.GetAddendCurve()->GetKeyframes().empty()));

                                        return loaded.GetAddendCurve()->GetKeyframes()[0].GetOutTangent() ==
                                               linearSlope;
                                    });
            AssertAssignsItsDefault(ConceptualAbstraction::WeightFunctions, "FloatSequence", "RerollOnSelect",
                                    floatSequence, RolledEntrySnippet,
                                    [](FloatSequenceWeightFunction& loaded) -> DefaultValue
                                    { return RerollsOnSelect(loaded); },
                                    [&lowRoll](AiCreationData& creationData) { creationData.SetRandomSource(lowRoll); });
            AssertAssignsItsDefault(ConceptualAbstraction::WeightFunctions, "Constant", "Veto", constant,
                                    "<WeightFunction Type=\"Constant\"/>",
                                    [](ConstantWeightFunction& loaded) -> DefaultValue
                                    { return loaded.GetWeights().GetMultiplier() == 0.0f; });
        }
    }
}
