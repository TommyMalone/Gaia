#include <doctest.h>

#include <Factories/AiCreationData.h>
#include <Factories/AttributeDescription.h>
#include <Factories/AttributeKind.h>
#include <Factories/ComponentDescription.h>
#include <Factories/ComponentFactory.h>
#include <Factories/ConceptualAbstraction.h>
#include <Factories/DescriptionBuilder.h>
#include <Factories/FactorySet.h>
#include <Factories/IAiComponent.h>
#include <Factories/SlotDescription.h>
#include <Helpers/LoadableComponent.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SameDescription.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/UnloadableComponent.h>
#include <Porting/Invariant.h>
#include <Specifications/SpecificationNode.h>
#include <Specifications/XmlSpecificationReader.h>
#include <Strings/AiString.h>

#include <algorithm>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Factories
{
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Factories::AttributeDescription;
    using Gaia::Core::Factories::AttributeKind;
    using Gaia::Core::Factories::ComponentDescription;
    using Gaia::Core::Factories::ComponentFactory;
    using Gaia::Core::Factories::ConceptualAbstraction;
    using Gaia::Core::Factories::DescriptionBuilder;
    using Gaia::Core::Factories::FactorySet;
    using Gaia::Core::Factories::IAiComponent;
    using Gaia::Core::Factories::SlotDescription;
    using Gaia::Core::Specifications::SpecificationNode;
    using Gaia::Core::Specifications::XmlSpecificationReader;
    using Gaia::Core::Strings::AiString;
    using Helpers::IsSameDescription;
    using Helpers::LoadableComponent;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;
    using Helpers::UnloadableComponent;

    /// <summary>
    ///     Covers <see cref="ComponentFactory{TBase}" />, what it builds, the failures it reports, the check it makes
    ///     against a type's description before and after Init, and what it says it holds.
    /// </summary>
    /// <remarks>
    ///     The registered components are <see cref="LoadableComponent" /> and <see cref="UnloadableComponent" />, whose
    ///     Inits succeed and fail on purpose, so the factory is exercised without depending on how any Gaia component loads.
    ///     Most tests register under <see cref="WidgetDescription" />, which names nothing. A test of the description check
    ///     registers under a widget whose name says what it takes. Nodes are parsed through
    ///     <see cref="XmlSpecificationReader" />, and reports are observed through a <see cref="RecordingLogSink" /> filed
    ///     under the source name. The element name Widget is arbitrary. The factory picks a type by the Type attribute alone
    ///     and uses the element name only in its reports.
    /// </remarks>
    class ComponentFactorySpec
    {
    public:
        ComponentFactorySpec()
        {
            BuildFactory();
        }

        void BuildFactory()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _factories = std::make_unique<FactorySet>();
            _factory = std::make_unique<ComponentFactory<IAiComponent>>();
        }

    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

    protected:
        static constexpr std::string_view SourceName = "factory.xml";

        static const ComponentDescription& WidgetDescription();

        /// <summary>
        ///     An inline element that takes nothing. The Bolt and Gear slots below hold it, as does every Part slot but the
        ///     bolted one.
        /// </summary>
        static const ComponentDescription& BareDescription();

        /// <summary>An inline Part whose own Bolt slot takes at least one child.</summary>
        static const ComponentDescription& BoltedPartDescription();

        static const ComponentDescription& WidgetWithOnePart();

        static const ComponentDescription& WidgetWithARequiredPart();

        static const ComponentDescription& WidgetWithABoltedPart();

        static const ComponentDescription& WidgetWithTwoGears();

        static const ComponentDescription& WidgetWithThreeGears();

        static const ComponentDescription& WidgetWithAnyGears();

        static const ComponentDescription& WidgetWithATarget();

        /// <summary>A widget with one Part at most beside any number of Gears, so a count has other slots' children to pass over.</summary>
        static const ComponentDescription& WidgetWithAPartAndGears();

        /// <summary>A widget reading Weight and Size, so an undescribed attribute can stand after described ones.</summary>
        static const ComponentDescription& WidgetWithWeightAndSize();

        std::unique_ptr<RecordingLogSink> _logSink;
        std::unique_ptr<FactorySet> _factories;
        std::unique_ptr<ComponentFactory<IAiComponent>> _factory;

        // Port only: the roots CreationDataFor parsed, kept for the test, since the creation data points at its node.
        std::vector<std::shared_ptr<SpecificationNode>> _roots;

        /// <summary>A widget description holding the one slot given and no attributes.</summary>
        static ComponentDescription Describe(const SlotDescription& slot)
        {
            return ComponentDescription("A widget.", {}, {slot});
        }

        /// <summary>Creation data whose node is the given document's root and whose reports reach the fixture's sink.</summary>
        AiCreationData CreationDataFor(std::string_view xml)
        {
            XmlSpecificationReader reader(*_logSink);
            std::shared_ptr<SpecificationNode> root;
            reader.TryRead(xml, SourceName, root);
            _roots.push_back(root);

            AiCreationData creationData(*root, *_factories);
            creationData.SetLogSink(*_logSink);
            return creationData;
        }

        /// <summary>A component whose Init refuses an element with no Part child in a sentence of its own.</summary>
        class PartWantingComponent final : public IAiComponent
        {
        public:
            /// <summary>Refuses a node with no children, reporting why in its own words, and loads one that has any.</summary>
            bool Init(AiCreationData& creationData) override
            {
                SpecificationNode& node = creationData.GetNode();

                if (node.GetChildren().empty())
                {
                    creationData.ReportError("Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " +
                                             node.GetNameSpelling() +
                                             " element wants a Part element that says what it is made of");
                    return false;
                }

                return true;
            }

        public:
            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "PartWantingComponent";
            }
        };

        // Port only: LoadableStandIn, what a creator that hands out the test's own LoadableComponent, as () => loadable
        // does, hands the factory here. The factory owns what a creator makes and frees one it refuses, so the test keeps
        // its component and the stand-in passes Init on to it.
        class LoadableStandIn final : public IAiComponent
        {
        private:
            LoadableComponent& _loadable;

        public:
            explicit LoadableStandIn(LoadableComponent& loadable) : _loadable(loadable)
            {
            }

            bool Init(AiCreationData& creationData) override
            {
                return _loadable.Init(creationData);
            }

            std::string_view GetTypeName() const override
            {
                return _loadable.GetTypeName();
            }
        };
    };

    // Port only: the members of ComponentFactorySpec's StaticFields in C# order, each defined from the ones before it.
    struct ComponentFactorySpec::StaticFields
    {
        ComponentDescription WidgetDescription{"A widget.", {}, {}};

        ComponentDescription BareDescription{"A piece that holds nothing.", {}, {}};

        ComponentDescription BoltedPartDescription{
            "A part that needs a bolt.", {}, {SlotDescription("Bolt", "Bolt", BareDescription, 1, SlotDescription::Unbounded)}};

        ComponentDescription WidgetWithOnePart = Describe(SlotDescription("Part", "Part", BareDescription, 0, 1));

        ComponentDescription WidgetWithARequiredPart = Describe(SlotDescription("Part", "Part", BareDescription, 1, 1));

        ComponentDescription WidgetWithABoltedPart =
            Describe(SlotDescription("Part", "Part", BoltedPartDescription, 0, 1));

        ComponentDescription WidgetWithTwoGears = Describe(SlotDescription("Gear", "Gear", BareDescription, 0, 2));

        ComponentDescription WidgetWithThreeGears =
            Describe(SlotDescription("Gear", "Gear", BareDescription, 3, SlotDescription::Unbounded));

        ComponentDescription WidgetWithAnyGears =
            Describe(SlotDescription("Gear", "Gear", BareDescription, 0, SlotDescription::Unbounded));

        ComponentDescription WidgetWithATarget =
            Describe(SlotDescription("OriginTarget", "OriginTarget", ConceptualAbstraction::Targets, 0, 1));

        ComponentDescription WidgetWithAPartAndGears{
            "A widget.",
            {},
            {
                SlotDescription("Part", "Part", BareDescription, 0, 1),
                SlotDescription("Gear", "Gear", BareDescription, 0, SlotDescription::Unbounded),
            }};

        ComponentDescription WidgetWithWeightAndSize{
            "A widget.",
            {
                AttributeDescription::Optional("Weight", "Weight", AttributeKind::Float, "1", "How heavy the widget is."),
                AttributeDescription::Optional("Size", "Size", AttributeKind::Float, "1", "How big the widget is."),
            },
            {}};
    };

    const ComponentFactorySpec::StaticFields& ComponentFactorySpec::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const ComponentDescription& ComponentFactorySpec::WidgetDescription()
    {
        return GetStaticFields().WidgetDescription;
    }

    const ComponentDescription& ComponentFactorySpec::BareDescription()
    {
        return GetStaticFields().BareDescription;
    }

    const ComponentDescription& ComponentFactorySpec::BoltedPartDescription()
    {
        return GetStaticFields().BoltedPartDescription;
    }

    const ComponentDescription& ComponentFactorySpec::WidgetWithOnePart()
    {
        return GetStaticFields().WidgetWithOnePart;
    }

    const ComponentDescription& ComponentFactorySpec::WidgetWithARequiredPart()
    {
        return GetStaticFields().WidgetWithARequiredPart;
    }

    const ComponentDescription& ComponentFactorySpec::WidgetWithABoltedPart()
    {
        return GetStaticFields().WidgetWithABoltedPart;
    }

    const ComponentDescription& ComponentFactorySpec::WidgetWithTwoGears()
    {
        return GetStaticFields().WidgetWithTwoGears;
    }

    const ComponentDescription& ComponentFactorySpec::WidgetWithThreeGears()
    {
        return GetStaticFields().WidgetWithThreeGears;
    }

    const ComponentDescription& ComponentFactorySpec::WidgetWithAnyGears()
    {
        return GetStaticFields().WidgetWithAnyGears;
    }

    const ComponentDescription& ComponentFactorySpec::WidgetWithATarget()
    {
        return GetStaticFields().WidgetWithATarget;
    }

    const ComponentDescription& ComponentFactorySpec::WidgetWithAPartAndGears()
    {
        return GetStaticFields().WidgetWithAPartAndGears;
    }

    const ComponentDescription& ComponentFactorySpec::WidgetWithWeightAndSize()
    {
        return GetStaticFields().WidgetWithWeightAndSize;
    }

    namespace
    {
        // Port only: the creators the tests register, as the C# lambdas () => new LoadableComponent() and
        // () => new UnloadableComponent().
        std::unique_ptr<IAiComponent> NewLoadable()
        {
            return std::make_unique<LoadableComponent>();
        }

        std::unique_ptr<IAiComponent> NewUnloadable()
        {
            return std::make_unique<UnloadableComponent>();
        }
    }

    TEST_SUITE("ComponentFactorySpec")
    {
        TEST_CASE_FIXTURE(ComponentFactorySpec, "CreatesTheComponentTheTypeNames")
        {
            _factory->Register("Loadable", NewLoadable, WidgetDescription());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\"/>");

            std::unique_ptr<IAiComponent> component;
            bool wasCreated = _factory->TryCreate(creationData, component);

            // Port: the cast is static, since the port has no RTTI and the factory made a LoadableComponent.
            auto* loadable = static_cast<LoadableComponent*>(component.get());

            CHECK(wasCreated == true);
            CHECK_MESSAGE((loadable != nullptr && loadable->GetReceivedCreationData() == &creationData),
                          "Init pulls from this data");
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "ReportsAnElementWithNoType")
        {
            AiCreationData creationData = CreationDataFor("<Widget/>");

            std::unique_ptr<IAiComponent> component;
            bool wasCreated = _factory->TryCreate(creationData, component);

            CHECK(wasCreated == false);
            CHECK(component == nullptr);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error factory.xml Line 1, the Widget element has no Type attribute",
                  });
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "ReportsATypeNobodyRegistered")
        {
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Missing\"/>");

            std::unique_ptr<IAiComponent> component;
            bool wasCreated = _factory->TryCreate(creationData, component);

            CHECK(wasCreated == false);
            CHECK(component == nullptr);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error factory.xml Line 1, the Widget element's type Missing is not registered",
                  });
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "ReportsAComponentThatFailsToInitialize")
        {
            _factory->Register("Unloadable", NewUnloadable, WidgetDescription());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Unloadable\"/>");

            std::unique_ptr<IAiComponent> component;
            bool wasCreated = _factory->TryCreate(creationData, component);

            CHECK(wasCreated == false);
            CHECK_MESSAGE(component == nullptr, "a component that could not load is not handed out");
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error factory.xml Line 1, the Widget element's type Unloadable failed to initialize",
                  });
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "ReplacesARegistrationWithTheSameName")
        {
            // A game overriding a built-in registers its name again, so the later creator and description must be the
            // ones kept.
            ComponentDescription replacement("The widget a game registered.", {}, {});

            _factory->Register("Widget", NewUnloadable, WidgetDescription());
            _factory->Register("Widget", NewLoadable, replacement);
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Widget\"/>");

            std::unique_ptr<IAiComponent> component;
            bool wasCreated = _factory->TryCreate(creationData, component);
            const ComponentDescription* description = nullptr;
            _factory->TryGetDescription("Widget", description);

            CHECK(wasCreated == true);
            // Port: Is.InstanceOf is the type name the component gives, and Is.SameAs is every field the same, since the
            // factory keeps a copy of the description.
            CHECK((component != nullptr && component->GetTypeName() == "LoadableComponent"));
            CHECK((description != nullptr && IsSameDescription(*description, replacement)));
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "ReportsTheDescriptionATypeWasRegisteredWith")
        {
            _factory->Register("Loadable", NewLoadable, WidgetDescription());

            const ComponentDescription* description = nullptr;
            bool isRegistered = _factory->TryGetDescription("Loadable", description);

            CHECK(isRegistered == true);
            // Port: Is.SameAs is every field the same, since the factory keeps a copy of the description.
            CHECK((description != nullptr && IsSameDescription(*description, WidgetDescription())));
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "ReportsNoDescriptionForATypeNobodyRegistered")
        {
            const ComponentDescription* description = nullptr;
            bool isRegistered = _factory->TryGetDescription("Missing", description);

            CHECK(isRegistered == false);
            CHECK(description == nullptr);
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "KeepsAReplacedTypeInItsFirstPlace")
        {
            _factory->Register("Widget", NewUnloadable, WidgetDescription());
            _factory->Register("Other", NewLoadable, WidgetDescription());
            _factory->Register("Widget", NewLoadable, WidgetDescription());

            CHECK(_factory->GetTypes() == std::vector<AiString>{"Widget", "Other"});
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "KeepsTheSpellingATypeWasRegisteredUnder")
        {
            // The table keeps the casing it met first, so the name is planted in another casing before the registration
            // and the two spellings can be told apart.
            AiString planted("gADGET");

            _factory->Register("Gadget", NewLoadable, WidgetDescription());

            CHECK_MESSAGE(planted.GetText() == "gADGET", "the table met the name in the planted casing first");
            CHECK(_factory->GetTypeSpellings().back() == "Gadget");
            CHECK_MESSAGE(_factory->GetTypes().back().GetText() == "gADGET", "the identity's own text is the table's");
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "TakesTheSpellingOfTheLatestRegistrationOfAName")
        {
            _factory->Register("Widget", NewUnloadable, WidgetDescription());
            _factory->Register("WIDGET", NewLoadable, WidgetDescription());

            CHECK(_factory->GetTypes().size() == 1);
            CHECK(_factory->GetTypeSpellings() == StringList{"WIDGET"});
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "RefusesAnAttributeItsDescriptionDoesNotName")
        {
            _factory->Register("Loadable", NewLoadable, WidgetDescription());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\" Ranck=\"10\"/>");

            std::unique_ptr<IAiComponent> component;
            bool wasCreated = _factory->TryCreate(creationData, component);

            CHECK(wasCreated == false);
            CHECK(component == nullptr);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error factory.xml Line 1, the Widget element does not take the Ranck attribute",
                  });
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "BuildsNothingForAnElementItRefuses")
        {
            int constructed = 0;

            _factory->Register(
                "Loadable",
                [&constructed]() -> std::unique_ptr<IAiComponent>
                {
                    constructed++;
                    return std::make_unique<LoadableComponent>();
                },
                WidgetDescription());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\" Ranck=\"10\"/>");

            std::unique_ptr<IAiComponent> discarded;
            _factory->TryCreate(creationData, discarded);

            CHECK_MESSAGE(constructed == 0, "the creator never runs for an element the check refuses");
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "RefusesAChildThatFillsNoSlot")
        {
            _factory->Register("Loadable", NewLoadable, WidgetDescription());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\">\n"
                                                          "    <Junk/>\n"
                                                          "</Widget>");

            std::unique_ptr<IAiComponent> component;
            bool wasCreated = _factory->TryCreate(creationData, component);

            CHECK(wasCreated == false);
            CHECK(component == nullptr);
            CHECK_MESSAGE((_logSink->GetEntries() ==
                              StringList{
                                  "Error factory.xml Line 2, the Widget element does not take Junk elements",
                              }),
                          "one line at the child's line, and no failed to initialize, since Init never ran");
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "RefusesASecondChildInASlotThatTakesOne")
        {
            _factory->Register("Loadable", NewLoadable, WidgetWithOnePart());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\">\n"
                                                          "    <Part/>\n"
                                                          "    <Part/>\n"
                                                          "</Widget>");

            std::unique_ptr<IAiComponent> discarded;
            bool wasCreated = _factory->TryCreate(creationData, discarded);

            CHECK(wasCreated == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error factory.xml Line 3, the Widget element takes only one Part element",
                  });
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "RefusesAChildPastABoundAboveOne")
        {
            _factory->Register("Loadable", NewLoadable, WidgetWithTwoGears());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\">\n"
                                                          "    <Gear/>\n"
                                                          "    <Gear/>\n"
                                                          "    <Gear/>\n"
                                                          "</Widget>");

            std::unique_ptr<IAiComponent> discarded;
            bool wasCreated = _factory->TryCreate(creationData, discarded);

            CHECK(wasCreated == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error factory.xml Line 4, the Widget element takes at most 2 Gear elements",
                  });
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "RefusesAnAttributeOnAnInlineChild")
        {
            _factory->Register("Loadable", NewLoadable, WidgetWithOnePart());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\">\n"
                                                          "    <Part Ranck=\"1\"/>\n"
                                                          "</Widget>");

            std::unique_ptr<IAiComponent> discarded;
            bool wasCreated = _factory->TryCreate(creationData, discarded);

            CHECK(wasCreated == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error factory.xml Line 2, the Part element does not take the Ranck attribute",
                  });
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "RefusesAChildOfAnInlineChild")
        {
            _factory->Register("Loadable", NewLoadable, WidgetWithOnePart());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\">\n"
                                                          "    <Part>\n"
                                                          "        <Bolt/>\n"
                                                          "    </Part>\n"
                                                          "</Widget>");

            std::unique_ptr<IAiComponent> discarded;
            bool wasCreated = _factory->TryCreate(creationData, discarded);

            CHECK(wasCreated == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error factory.xml Line 3, the Part element does not take Bolt elements",
                  });
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "RefusesATypeOnAnInlineChild")
        {
            // An inline element is read by its owner under its name, so a Type there picks nothing and is a stray.
            _factory->Register("Loadable", NewLoadable, WidgetWithOnePart());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\">\n"
                                                          "    <Part Type=\"Loadable\"/>\n"
                                                          "</Widget>");

            std::unique_ptr<IAiComponent> discarded;
            bool wasCreated = _factory->TryCreate(creationData, discarded);

            CHECK(wasCreated == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error factory.xml Line 2, the Part element does not take the Type attribute",
                  });
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "TakesTheTypeOfAComponentDescribedWithoutAnAbstraction")
        {
            // A game may describe a component with the one-argument builder, which records no abstraction. The factory
            // still picked the component by its Type, so the Type is not refused.
            ComponentDescription withoutAbstraction = DescriptionBuilder("A widget described with no abstraction.").Build();

            _factory->Register("Loadable", NewLoadable, withoutAbstraction);
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\"/>");

            std::unique_ptr<IAiComponent> discarded;
            bool wasCreated = _factory->TryCreate(creationData, discarded);

            CHECK_FALSE(withoutAbstraction.GetAbstraction().has_value());
            CHECK(wasCreated == true);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "LeavesATypePickedChildToItsOwnFactory")
        {
            // The owner's Init builds a child of an abstraction's slot through that child's factory, which checks it
            // then. This owner builds nothing, so the stray attribute on the child is never checked.
            _factory->Register("Loadable", NewLoadable, WidgetWithATarget());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\">\n"
                                                          "    <OriginTarget Type=\"Position\" Ranck=\"1\"/>\n"
                                                          "</Widget>");

            std::unique_ptr<IAiComponent> discarded;
            bool wasCreated = _factory->TryCreate(creationData, discarded);

            CHECK(wasCreated == true);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "ReportsOnlyTheFirstThingItRefuses")
        {
            _factory->Register("Loadable", NewLoadable, WidgetDescription());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\" Ranck=\"1\">\n"
                                                          "    <Junk/>\n"
                                                          "</Widget>");

            std::unique_ptr<IAiComponent> discarded;
            _factory->TryCreate(creationData, discarded);

            CHECK_MESSAGE((_logSink->GetEntries() ==
                              StringList{
                                  "Error factory.xml Line 1, the Widget element does not take the Ranck attribute",
                              }),
                          "the attribute comes first in document order, and loading stops at the first error");
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "SpellsTheElementAsTheDocumentDoes")
        {
            // The table keeps the casing it met first, so the name is planted in the description's casing before the
            // document is parsed, and the report shows which of the two spellings it prints.
            AiString planted("Sprocket");

            _factory->Register("Loadable", NewLoadable, WidgetDescription());
            AiCreationData creationData = CreationDataFor("<sPROCKET Type=\"Loadable\" Ranck=\"1\"/>");

            std::unique_ptr<IAiComponent> discarded;
            _factory->TryCreate(creationData, discarded);

            CHECK_MESSAGE(planted.GetText() == "Sprocket", "the table met the name in the planted casing first");
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error factory.xml Line 1, the sPROCKET element does not take the Ranck attribute",
                  });
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "SpellsTheElementAsTheDocumentDoesInItsOwnThreeLines")
        {
            // The factory refuses an element itself for no Type, for a Type nothing registered and for an Init that failed.
            // The name is planted in another casing first, so each of the three lines shows the element as the document
            // spells it.
            AiString planted("Cog");

            _factory->Register("Unloadable", NewUnloadable, WidgetDescription());

            // Port: each creation data is a named local, declared just before its call, since TryCreate takes it by
            // reference.
            std::unique_ptr<IAiComponent> discarded;
            AiCreationData noType = CreationDataFor("<cOG/>");
            _factory->TryCreate(noType, discarded);
            AiCreationData missingType = CreationDataFor("<cOG Type=\"Missing\"/>");
            _factory->TryCreate(missingType, discarded);
            AiCreationData unloadableType = CreationDataFor("<cOG Type=\"Unloadable\"/>");
            _factory->TryCreate(unloadableType, discarded);

            CHECK_MESSAGE(planted.GetText() == "Cog", "the table met the name in the planted casing first");
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error factory.xml Line 1, the cOG element has no Type attribute",
                      "Error factory.xml Line 1, the cOG element's type Missing is not registered",
                      "Error factory.xml Line 1, the cOG element's type Unloadable failed to initialize",
                  });
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "RefusesAnEmptySlotItsComponentDoesNotRefuse")
        {
            LoadableComponent loadable;

            // Port: the creator hands out a LoadableStandIn, which passes Init on to the test's own component.
            _factory->Register(
                "Loadable", [&loadable]() -> std::unique_ptr<IAiComponent>
                { return std::make_unique<LoadableStandIn>(loadable); },
                WidgetWithARequiredPart());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\"/>");

            std::unique_ptr<IAiComponent> component;
            bool wasCreated = _factory->TryCreate(creationData, component);

            CHECK_MESSAGE(loadable.GetInitCount() == 1, "the minimum is checked after Init returns true");
            CHECK(wasCreated == false);
            CHECK(component == nullptr);
            CHECK_MESSAGE((_logSink->GetEntries() ==
                              StringList{
                                  "Error factory.xml Line 1, the Widget element has no Part element",
                              }),
                          "one line, with no failed to initialize, since Init succeeded and the refusal is the factory's");
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "RefusesASlotShortOfAMinimumAboveOne")
        {
            _factory->Register("Loadable", NewLoadable, WidgetWithThreeGears());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\">\n"
                                                          "    <Gear/>\n"
                                                          "    <Gear/>\n"
                                                          "</Widget>");

            std::unique_ptr<IAiComponent> discarded;
            bool wasCreated = _factory->TryCreate(creationData, discarded);

            CHECK(wasCreated == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error factory.xml Line 1, the Widget element has fewer than 3 Gear elements",
                  });
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "ReportsAComponentsOwnRefusalOfAShortSlotAlone")
        {
            _factory->Register(
                "Wanting", []() -> std::unique_ptr<IAiComponent> { return std::make_unique<PartWantingComponent>(); },
                WidgetWithARequiredPart());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Wanting\"/>");

            std::unique_ptr<IAiComponent> discarded;
            bool wasCreated = _factory->TryCreate(creationData, discarded);

            const StringList& entries = _logSink->GetEntries();

            CHECK(wasCreated == false);
            CHECK_MESSAGE((
                entries ==
                    StringList{
                        "Error factory.xml Line 1, the Widget element wants a Part element that says what it is made of",
                        "Error factory.xml Line 1, the Widget element's type Wanting failed to initialize",
                    }),
                "the component's own sentence is reported first, and the factory never counts the slot");
            CHECK(std::none_of(entries.begin(), entries.end(), [](const std::string& entry)
                               { return entry.find("has no Part element") != std::string::npos; }));
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "TakesNoChildrenInASlotWhoseMinimumIsZero")
        {
            _factory->Register("Loadable", NewLoadable, WidgetWithOnePart());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\"/>");

            std::unique_ptr<IAiComponent> discarded;
            bool wasCreated = _factory->TryCreate(creationData, discarded);

            CHECK(wasCreated == true);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "RefusesAShortSlotInsideAnInlineChild")
        {
            LoadableComponent loadable;

            // Port: the creator hands out a LoadableStandIn, which passes Init on to the test's own component.
            _factory->Register(
                "Loadable", [&loadable]() -> std::unique_ptr<IAiComponent>
                { return std::make_unique<LoadableStandIn>(loadable); },
                WidgetWithABoltedPart());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\">\n"
                                                          "    <Part/>\n"
                                                          "</Widget>");

            std::unique_ptr<IAiComponent> discarded;
            bool wasCreated = _factory->TryCreate(creationData, discarded);

            CHECK_MESSAGE(loadable.GetInitCount() == 1, "the inline minimum is checked after Init as well");
            CHECK(wasCreated == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error factory.xml Line 2, the Part element has no Bolt element",
                  });
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "RefusesAnUndescribedAttributeAfterDescribedOnes")
        {
            _factory->Register("Loadable", NewLoadable, WidgetWithWeightAndSize());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\" Weight=\"2\" Size=\"3\" Ranck=\"1\"/>");

            std::unique_ptr<IAiComponent> discarded;
            bool wasCreated = _factory->TryCreate(creationData, discarded);

            CHECK(wasCreated == false);
            CHECK_MESSAGE((_logSink->GetEntries() ==
                              StringList{
                                  "Error factory.xml Line 1, the Widget element does not take the Ranck attribute",
                              }),
                          "the described attributes before it pass, and the last one is the one named");
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "SpellsTheAttributeAsTheDocumentDoes")
        {
            // The table keeps the casing it met first, so the attribute name is planted in one casing before the document
            // writes it in another, and the report shows which spelling it prints.
            AiString planted("Wobble");

            _factory->Register("Loadable", NewLoadable, WidgetDescription());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\" wOBBLE=\"1\"/>");

            std::unique_ptr<IAiComponent> discarded;
            _factory->TryCreate(creationData, discarded);

            CHECK_MESSAGE(planted.GetText() == "Wobble", "the table met the name in the planted casing first");
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error factory.xml Line 1, the Widget element does not take the wOBBLE attribute",
                  });
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "RefusesAJunkChildAfterChildrenItTakes")
        {
            _factory->Register("Loadable", NewLoadable, WidgetWithAnyGears());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\">\n"
                                                          "    <Gear/>\n"
                                                          "    <Gear/>\n"
                                                          "    <Junk/>\n"
                                                          "</Widget>");

            std::unique_ptr<IAiComponent> discarded;
            bool wasCreated = _factory->TryCreate(creationData, discarded);

            CHECK(wasCreated == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error factory.xml Line 4, the Widget element does not take Junk elements",
                  });
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "SpellsTheChildAsTheDocumentDoesInACountRefusal")
        {
            // The second child is the one refused, so the sentence spells it as that child's tag does.
            _factory->Register("Loadable", NewLoadable, WidgetWithOnePart());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\">\n"
                                                          "    <Part/>\n"
                                                          "    <pART/>\n"
                                                          "</Widget>");

            std::unique_ptr<IAiComponent> discarded;
            _factory->TryCreate(creationData, discarded);

            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error factory.xml Line 3, the Widget element takes only one pART element",
                  });
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "TakesAChildAtItsSlotsBound")
        {
            _factory->Register("Loadable", NewLoadable, WidgetWithTwoGears());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\">\n"
                                                          "    <Gear/>\n"
                                                          "    <Gear/>\n"
                                                          "</Widget>");

            std::unique_ptr<IAiComponent> discarded;
            bool wasCreated = _factory->TryCreate(creationData, discarded);

            CHECK_MESSAGE(wasCreated == true, "the bound is the most a slot takes, and the second gear is at it");
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "CountsOnlyTheChildrenOfTheSlotItBounds")
        {
            // Two gears stand before the one part, and neither counts against the part's bound of one.
            _factory->Register("Loadable", NewLoadable, WidgetWithAPartAndGears());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\">\n"
                                                          "    <Gear/>\n"
                                                          "    <Gear/>\n"
                                                          "    <Part/>\n"
                                                          "</Widget>");

            std::unique_ptr<IAiComponent> discarded;
            bool wasCreated = _factory->TryCreate(creationData, discarded);

            CHECK(wasCreated == true);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(ComponentFactorySpec, "TakesASlotFilledToItsMinimum")
        {
            _factory->Register("Loadable", NewLoadable, WidgetWithThreeGears());
            AiCreationData creationData = CreationDataFor("<Widget Type=\"Loadable\">\n"
                                                          "    <Gear/>\n"
                                                          "    <Gear/>\n"
                                                          "    <Gear/>\n"
                                                          "</Widget>");

            std::unique_ptr<IAiComponent> discarded;
            bool wasCreated = _factory->TryCreate(creationData, discarded);

            CHECK_MESSAGE(wasCreated == true, "the minimum is the fewest a slot takes, and three gears meet it");
            CHECK(_logSink->GetEntries().empty());
        }
    }
}
