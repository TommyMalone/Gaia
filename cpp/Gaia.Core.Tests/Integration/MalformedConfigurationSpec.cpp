#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Brains/Brain.h>
#include <Considerations/ConsiderationBase.h>
#include <Factories/AiCreationData.h>
#include <Factories/AttributeDescription.h>
#include <Factories/AttributeKind.h>
#include <Factories/ComponentDescription.h>
#include <Factories/FactorySet.h>
#include <Factories/GaiaLoader.h>
#include <Factories/IComponentFactory.h>
#include <Factories/SlotDescription.h>
#include <Helpers/IntegrationFiles.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/RecordAction.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StandingStringTableSink.h>
#include <Porting/Invariant.h>
#include <Services/Log/ILogSink.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Services/Time/ManualTimeSource.h>
#include <Specifications/SpecificationNode.h>
#include <Specifications/XmlSpecificationReader.h>
#include <Specifications/XmlSpecificationWriter.h>
#include <Strings/AiString.h>
#include <Strings/AiStringTable.h>

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace Gaia::Core::Tests::Integration
{
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Factories::AttributeDescription;
    using Gaia::Core::Factories::AttributeKind;
    using Gaia::Core::Factories::ComponentDescription;
    using Gaia::Core::Factories::FactorySet;
    using Gaia::Core::Factories::GaiaLoader;
    using Gaia::Core::Factories::SlotDescription;
    using Gaia::Core::Services::Log::ILogSink;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Specifications::SpecificationNode;
    using Gaia::Core::Specifications::XmlSpecificationReader;
    using Gaia::Core::Specifications::XmlSpecificationWriter;
    using Gaia::Core::Strings::AiString;
    using Gaia::Core::Strings::AiStringTable;
    using Helpers::IntegrationFiles;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordAction;
    using Helpers::RecordingLogSink;
    using Helpers::StandingStringTableSink;
    using Helpers::StringList;

    /// <summary>Covers loading a configuration with one piece made malformed.</summary>
    /// <remarks>
    ///     <para>
    ///         A component that logs its child's failure and loads anyway leaves a brain that loads with part of its file
    ///         missing, so the tests over the shipped files assert on the whole load. Each makes its change to every element
    ///         the change applies to, one element at a time and each in a fresh parse of the file. The changed tree is written
    ///         back out and loaded as text. The first error of a refused load is the changed element's own, and each enclosing
    ///         component's failure follows it. So the first error is the one each test expects to name what the change broke.
    ///     </para>
    ///     <para>
    ///         Which attributes and children a test changes is read from the element's description, the one the factory
    ///         holds it to. The kind of each attribute, whether it is required and the minimum of each slot all come from
    ///         there.
    ///     </para>
    /// </remarks>
    class MalformedConfigurationSpec
    {
    public:
        // Port only: the destructor, which points the string table back at the sink it held before the fixture, since
        // every loader a test makes points it at a sink the test frees. In C# the collector keeps that sink alive.
        ~MalformedConfigurationSpec()
        {
            AiStringTable::SetLogSink(_standingStringTableSink);
        }

    protected:
        /// <summary>A Type no factory registers.</summary>
        static constexpr std::string_view UnregisteredType = "Unregistered";

        /// <summary>Text that reads as no bool, number, tuple or enumeration name.</summary>
        static constexpr std::string_view UnreadableText = "unreadable";

        static constexpr std::string_view ShippedFileNames[] = {"guard.xml", "sniper.xml"};

        // Port only: Change, the C# tuple (string holds, string error, Action<SpecificationNode> make), with the same
        // field names. The change is kept in the list, so it is a std::function.
        struct Change
        {
            std::string holds;
            std::string error;
            std::function<void(SpecificationNode&)> make;
        };

        // Port only: Element, the C# tuple (SpecificationNode element, ComponentDescription description), with the same
        // field names. The element is held by std::shared_ptr, so the list keeps the parsed tree alive as the C# list
        // does, and the description is a copy, since the port copies descriptions and the factory set that holds a
        // registered one is freed when ElementsOf returns.
        struct Element
        {
            std::shared_ptr<SpecificationNode> element;
            ComponentDescription description;
        };

        // Port only: the sink the string table held before the fixture, which the destructor puts back.
        ILogSink& _standingStringTableSink = AiStringTable::GetLogSink();

        /// <summary>
        ///     Asserts that each shipped file loads as written, and that it fails the whole load with each change the given
        ///     method adds for one of its elements.
        /// </summary>
        /// <remarks>Each change is made to the element at the same place in a fresh parse, so no change meets another.</remarks>
        /// <param name="addChanges">
        ///     Adds the changes that apply to an element, given the element and its description, each as what
        ///     the changed element holds, text its first error carries, and the change itself.
        /// </param>
        // Port: the method passed in and called at once is a template parameter.
        template <typename TAddChanges>
        static void AssertEveryChangeFailsTheLoad(TAddChanges addChanges)
        {
            for (std::string_view fileName : ShippedFileNames)
            {
                std::string text = IntegrationFiles::ReadAllText(IntegrationFiles::PathOf(fileName));
                std::vector<Element> elements = ElementsOf(text, fileName);

                // Port: the sink the C# makes inline is a named local, since Loads takes it by reference.
                RecordingLogSink asWrittenSink;
                // Port only: puts the string table's sink back before asWrittenSink is freed, since the loader points the
                // table at it. In C# the collector keeps the sink alive.
                StandingStringTableSink standingAsWrittenSink;
                CHECK_MESSAGE(Loads(text, fileName, asWrittenSink) == true, (std::string(fileName) + " loads as written"));

                for (int index = 0; index < static_cast<int>(elements.size()); index++)
                {
                    std::vector<Change> changes;
                    addChanges(*elements[static_cast<std::size_t>(index)].element,
                               elements[static_cast<std::size_t>(index)].description, changes);

                    for (const auto& [holds, error, make] : changes)
                    {
                        std::vector<Element> fresh = ElementsOf(text, fileName);
                        make(*fresh[static_cast<std::size_t>(index)].element);

                        RecordingLogSink logSink;
                        // Port only: puts the string table's sink back before logSink is freed, as above.
                        StandingStringTableSink standingLogSink;
                        std::string subject =
                            std::string(fileName) + " line " +
                            Porting::FormatInvariant(elements[static_cast<std::size_t>(index)].element->GetLineNumber()) +
                            ", the " + elements[static_cast<std::size_t>(index)].element->GetNameSpelling() +
                            " element with " + holds;

                        CHECK_MESSAGE(Loads(XmlSpecificationWriter().Write(*fresh[0].element), fileName, logSink) == false,
                                      subject);
                        // Port: Does.Contain is a search of the text.
                        CHECK_MESSAGE(FirstError(logSink).find(error) != std::string::npos, subject);
                    }
                }
            }
        }

        /// <summary>
        ///     Parses the text and lists every element, the root first and the rest in document order, each with its
        ///     description.
        /// </summary>
        static std::vector<Element> ElementsOf(std::string_view configurationText, std::string_view fileName)
        {
            // Port: the reader and its sink the C# makes inline are named locals.
            RecordingLogSink readerSink;
            XmlSpecificationReader reader(readerSink);
            // Port only: the local the C# declares inside the call as out SpecificationNode? root.
            std::shared_ptr<SpecificationNode> root;
            reader.TryRead(configurationText, fileName, root);

            std::unique_ptr<FactorySet> factories = BuildFactories();
            std::vector<Element> elements;
            REQUIRE(root != nullptr);
            Collect(root, factories->GetRoot(), *factories, elements);
            return elements;
        }

        /// <summary>Adds the element and then every element beneath it, finding each child's description through its slot.</summary>
        // Port: the element is passed as the std::shared_ptr that holds it, which the list keeps.
        static void Collect(
            const std::shared_ptr<SpecificationNode>& element,
            const ComponentDescription& description,
            FactorySet& factories,
            std::vector<Element>& elements)
        {
            elements.push_back(Element{element, description});

            for (const std::shared_ptr<SpecificationNode>& child : element->GetChildren())
            {
                REQUIRE(SlotOf(description, child->GetName()) != nullptr);
                const SlotDescription& slot = *SlotOf(description, child->GetName());
                const ComponentDescription* childDescription = slot.GetInline();

                // A child that is not inline is a component, described under its Type by its slot's factory.
                if (childDescription == nullptr)
                {
                    REQUIRE(slot.GetAbstraction().has_value());
                    factories.Factory(slot.GetAbstraction().value()).TryGetDescription(child->GetType(), childDescription);
                }

                REQUIRE(childDescription != nullptr);
                Collect(child, *childDescription, factories, elements);
            }
        }

        /// <summary>Loads a brain from the text with the factories the shipped files need.</summary>
        static bool Loads(std::string_view configurationText, std::string_view fileName, RecordingLogSink& logSink)
        {
            // Port: the factory set, the clock and the master source the C# makes inline are named locals, since the
            // loader holds them by address.
            std::unique_ptr<FactorySet> factories = BuildFactories();
            ManualTimeSource timeSource;
            Xoshiro128RandomSource master(1);
            GaiaLoader loader(*factories, timeSource, &master, &logSink);

            // Port only: the local the C# discards as out _.
            std::unique_ptr<Brain> discarded;
            return loader.TryLoadBrain(configurationText, fileName, discarded);
        }

        /// <summary>The built-in factories with the Record action the shipped files write registered beside them.</summary>
        // Port: the set is handed back through a std::unique_ptr, since a FactorySet is neither copied nor moved.
        static std::unique_ptr<FactorySet> BuildFactories()
        {
            std::unique_ptr<FactorySet> factories = std::make_unique<FactorySet>();
            // Port: the list the C# makes for each action is one list every action shares, held as a local static, since
            // an action holds its list by reference and must not outlive it. No brain these specs load is run, so nothing
            // writes to it.
            factories->GetActions().Register(
                "Record",
                []() -> std::unique_ptr<ActionBase>
                {
                    static StringList log;
                    return std::make_unique<RecordAction>(log);
                },
                RecordAction::Description());
            return factories;
        }

        /// <summary>The first error the sink recorded, or empty text when it recorded none.</summary>
        static std::string FirstError(const RecordingLogSink& logSink)
        {
            for (const std::string& entry : logSink.GetEntries())
            {
                if (entry.starts_with("Error"))
                {
                    return entry;
                }
            }

            return std::string();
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
    };

    TEST_SUITE("MalformedConfigurationSpec")
    {
        TEST_CASE_FIXTURE(MalformedConfigurationSpec, "RefusesAShippedConfigurationWithAnyOneChildOfAnUnregisteredType")
        {
            AssertEveryChangeFailsTheLoad(
                [](SpecificationNode& element, const ComponentDescription&, std::vector<Change>& changes)
                {
                    // The root and the inline elements, such as True and Entry, carry no Type, since no factory builds them.
                    if (!element.GetType().IsEmpty())
                    {
                        changes.push_back(Change{
                            "the Type " + std::string(UnregisteredType),
                            "type " + std::string(UnregisteredType) + " is not registered",
                            [](SpecificationNode& changed)
                            {
                                // A node's Type is fixed when it is built, so a new node takes the element's place. It
                                // carries nothing more, since the factory refuses an unregistered Type before reading
                                // anything else.
                                SpecificationNode& parent = *changed.GetParent();
                                // Port: C# evaluates the arguments left to right, and C++ leaves their order open, so
                                // the removal is taken into a local first.
                                int removedIndex = parent.RemoveChild(changed);
                                parent.InsertChild(removedIndex,
                                                   std::make_shared<SpecificationNode>(changed.GetNameSpelling(),
                                                                                       UnregisteredType));
                            }});
                    }
                });
        }

        TEST_CASE_FIXTURE(MalformedConfigurationSpec, "RefusesAShippedConfigurationWithAnyOneAttributeUnreadable")
        {
            AssertEveryChangeFailsTheLoad(
                [](SpecificationNode& element, const ComponentDescription& description, std::vector<Change>& changes)
                {
                    for (const std::string& spelling : element.GetAttributeSpellings())
                    {
                        AttributeKind kind = AttributeOf(description, spelling)->GetKind();

                        // Text and a variable's name read any text, so only an attribute of another kind can be unreadable.
                        if (kind != AttributeKind::String && kind != AttributeKind::VariableName)
                        {
                            changes.push_back(Change{
                                spelling + " \"" + std::string(UnreadableText) + "\"",
                                "'s " + spelling + " is not ",
                                [spelling](SpecificationNode& changed) { changed.SetAttribute(spelling, UnreadableText); }});
                        }
                    }
                });
        }

        TEST_CASE_FIXTURE(MalformedConfigurationSpec, "RefusesAShippedConfigurationWithAnyOneRequiredChildRemoved")
        {
            AssertEveryChangeFailsTheLoad(
                [](SpecificationNode& element, const ComponentDescription& description, std::vector<Change>& changes)
                {
                    for (int index = 0; index < static_cast<int>(element.GetChildren().size()); index++)
                    {
                        SpecificationNode& child = *element.GetChildren()[static_cast<std::size_t>(index)];
                        int childIndex = index;

                        if (SlotOf(description, child.GetName())->GetMinCount() > 0)
                        {
                            changes.push_back(Change{
                                "no " + child.GetNameSpelling() + " element",
                                child.GetNameSpelling(),
                                [childIndex](SpecificationNode& changed)
                                { changed.RemoveChild(*changed.GetChildren()[static_cast<std::size_t>(childIndex)]); }});
                        }
                    }
                });
        }

        TEST_CASE_FIXTURE(MalformedConfigurationSpec, "RefusesAShippedConfigurationWithAnyOneRequiredAttributeRemoved")
        {
            AssertEveryChangeFailsTheLoad(
                [](SpecificationNode& element, const ComponentDescription& description, std::vector<Change>& changes)
                {
                    for (const std::string& spelling : element.GetAttributeSpellings())
                    {
                        if (AttributeOf(description, spelling)->IsRequired())
                        {
                            changes.push_back(Change{"no " + spelling,
                                                     "has no " + spelling + " attribute",
                                                     [spelling](SpecificationNode& changed)
                                                     { changed.RemoveAttribute(spelling); }});
                        }
                    }
                });
        }

        TEST_CASE_FIXTURE(MalformedConfigurationSpec, "RefusesEachWeightsElementHoldingAnUnreadableValue")
        {
            // Neither shipped file writes a Missing element under a Distance consideration, and neither writes a String
            // weight function, so each is loaded from a snippet of its own.
            const std::string_view distanceMissing = "<Consideration Type=\"Distance\">\n"
                                                     "    <From Type=\"Self\"/>\n"
                                                     "    <To Type=\"Position\" Position=\"(0, 0, 150)\"/>\n"
                                                     "    <Missing Veto=\"sometimes\"/>\n"
                                                     "    <WeightFunction Type=\"Constant\"/>\n"
                                                     "</Consideration>";
            const std::string_view stringDefault = "<Consideration Type=\"StringVariable\" Variable=\"Stance\">\n"
                                                   "    <WeightFunction Type=\"String\">\n"
                                                   "        <Default Veto=\"sometimes\"/>\n"
                                                   "    </WeightFunction>\n"
                                                   "</Consideration>";
            // Port: the C# tuples are pairs, deconstructed with the C# names.
            std::pair<std::string_view, std::string_view> cases[] = {
                {distanceMissing, "Line 4, the Missing element's Veto is not true or false, it reads \"sometimes\""},
                {stringDefault, "Line 3, the Default element's Veto is not true or false, it reads \"sometimes\""},
            };

            for (const auto& [snippet, refusal] : cases)
            {
                RecordingLogSink logSink;
                // Port: the creation data is the parsed snippet's, which holds the root and the factory set it points at.
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, logSink);
                AiCreationData& creationData = parsed.CreationData;

                // Port only: the local the C# discards as out _.
                std::unique_ptr<ConsiderationBase> discarded;
                CHECK_MESSAGE(creationData.GetFactories().GetConsiderations().TryCreate(creationData, discarded) == false,
                              std::string(refusal));
                CHECK(FirstError(logSink) == "Error guard.xml " + std::string(refusal));
            }
        }
    }
}
