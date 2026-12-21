#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Brains/Brain.h>
#include <Considerations/ConsiderationBase.h>
#include <Considerations/GroupConsiderationBase.h>
#include <Considerations/WeightedConsiderationBase.h>
#include <Factories/AiCreationData.h>
#include <Factories/AttributeDescription.h>
#include <Factories/AttributeKind.h>
#include <Factories/ComponentDescription.h>
#include <Factories/ConceptualAbstraction.h>
#include <Factories/DescriptionBuilder.h>
#include <Factories/FactorySet.h>
#include <Factories/GaiaLoader.h>
#include <Options/ConsiderationAndActionOption.h>
#include <Options/OptionBase.h>
#include <Porting/Numbers.h>
#include <Reasoners/ReasonerBase.h>
#include <Reasoners/RuleBasedReasoner.h>
#include <Services/Random/FixedRandomSource.h>
#include <Services/Time/ManualTimeSource.h>
#include <Spatial/Vector3.h>
#include <Specifications/SpecificationNode.h>
#include <Targets/TargetBase.h>
#include <WeightFunctions/WeightFunctionBase.h>
#include <WeightFunctions/WeightValues.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "Helpers/StandingStringTableSink.h"
#include "HostRecordAction.h"
#include "ListLogSink.h"

namespace Gaia::Core::HostSpecs
{
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Considerations::GroupConsiderationBase;
    using Gaia::Core::Considerations::WeightedConsiderationBase;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Factories::AttributeDescription;
    using Gaia::Core::Factories::AttributeKind;
    using Gaia::Core::Factories::ComponentDescription;
    using Gaia::Core::Factories::ConceptualAbstraction;
    using Gaia::Core::Factories::DescriptionBuilder;
    using Gaia::Core::Factories::FactorySet;
    using Gaia::Core::Factories::GaiaLoader;
    using Gaia::Core::Options::ConsiderationAndActionOption;
    using Gaia::Core::Options::OptionBase;
    using Gaia::Core::Reasoners::RuleBasedReasoner;
    using Gaia::Core::Services::Random::FixedRandomSource;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Specifications::SpecificationNode;
    using Gaia::Core::Targets::TargetBase;
    using Gaia::Core::WeightFunctions::WeightFunctionBase;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::StandingStringTableSink;

    /// <summary>
    ///     Proves a game-defined consideration built against the public surface alone can hold a game-defined weight
    ///     function and score an option with it. The same surface lets the loader build the components a game registers,
    ///     holding each element to the description registered with its type, and lets a game's own group pass its option to
    ///     the considerations it holds.
    /// </summary>
    /// <remarks>
    ///     The shipped weight functions are made by loading, so a consideration assembled in code brings a function of
    ///     the game's own. The reasoner the setup assembles holds a derived consideration that sets its own WeightFunction and
    ///     hands its distance to the function's CalculateFloat. The option's weight comes from its default tuning
    ///     consideration, and the function's neutral values or veto decide whether the option is selected.
    /// </remarks>
    class GameDefinedConsiderationHostSpec
    {
    public:
        GameDefinedConsiderationHostSpec()
        {
            AssembleReasoner();
        }

        void AssembleReasoner()
        {
            _selections = std::make_unique<std::vector<std::string>>();
            // Port: the option owns the consideration, and the fixture keeps a pointer to it.
            std::unique_ptr<HostDistanceConsideration> ownedDistance =
                std::make_unique<HostDistanceConsideration>(std::make_unique<HostRangeWeightFunction>(10.0f));
            _distance = ownedDistance.get();

            // Port: each option, action and reasoner is handed to its owner with std::move.
            std::unique_ptr<ConsiderationAndActionOption> approach =
                std::make_unique<ConsiderationAndActionOption>("Approach");
            approach->AddConsideration(std::move(ownedDistance));
            approach->AddAction(std::make_unique<HostRecordAction>("Close", *_selections));

            std::unique_ptr<ConsiderationAndActionOption> idle = std::make_unique<ConsiderationAndActionOption>("Idle");
            idle->AddAction(std::make_unique<HostRecordAction>("Stand", *_selections));

            _reasoner = std::make_unique<RuleBasedReasoner>();
            _reasoner->AddOption(std::move(approach));
            _reasoner->AddOption(std::move(idle));
            _reasoner->Enable();
        }

    protected:
        /// <summary>A game-defined consideration reading a distance the game writes, scored by whatever function it holds.</summary>
        class HostDistanceConsideration final : public WeightedConsiderationBase
        {
        public:
            // Port: the consideration owns the function it is given.
            explicit HostDistanceConsideration(std::unique_ptr<WeightFunctionBase> weightFunction)
            {
                SetWeightFunction(std::move(weightFunction));
            }

            /// <summary>The distance the game measured, in meters.</summary>
            float GetDistance() const
            {
                return _distance;
            }

            /// <summary>The distance the game measured, in meters.</summary>
            void SetDistance(float value)
            {
                _distance = value;
            }

        protected:
            /// <inheritdoc />
            std::string_view GetQueryPhrase() const override
            {
                return "a float";
            }

            /// <summary>Reports failure, since this consideration is assembled rather than loaded.</summary>
            bool OnInit([[maybe_unused]] AiCreationData& creationData) override
            {
                return false;
            }

            /// <inheritdoc />
            bool CanConvert(WeightFunctionBase& weightFunction) override
            {
                return weightFunction.ConvertsFloat();
            }

            /// <summary>Hands the distance to the function as a float.</summary>
            WeightValues CalculateWeights(WeightFunctionBase& weightFunction) override
            {
                return weightFunction.CalculateFloat(GetDistance());
            }

        public:
            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "HostDistanceConsideration";
            }

        private:
            // Backing field of the auto-property above.
            float _distance = 0.0f;
        };

        /// <summary>
        ///     A game-defined weighted consideration the loader builds, which measures a fixed distance and hands it to the
        ///     WeightFunction child its description takes from its base.
        /// </summary>
        class HostRangeConsideration final : public WeightedConsiderationBase
        {
        private:
            // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first
            // time one is read.
            struct StaticFields;

            // Port only: the shared StaticFields.
            static const StaticFields& GetStaticFields();

        public:
            /// <summary>
            ///     Describes the consideration for the test that registers it, the WeightFunction slot its base reads and nothing
            ///     more.
            /// </summary>
            static const ComponentDescription& Description();

        protected:
            /// <inheritdoc />
            std::string_view GetQueryPhrase() const override
            {
                return "a float";
            }

            /// <summary>Builds the WeightFunction child, which the factory has already held to one.</summary>
            bool OnInit(AiCreationData& creationData) override
            {
                SpecificationNode& node = creationData.GetNode();

                for (int index = 0; index < static_cast<int>(node.GetChildren().size()); index++)
                {
                    if (!TryLoadWeightFunction(*node.GetChildren()[static_cast<std::size_t>(index)], creationData))
                    {
                        return false;
                    }
                }

                return true;
            }

            /// <inheritdoc />
            bool CanConvert(WeightFunctionBase& weightFunction) override
            {
                return weightFunction.ConvertsFloat();
            }

            /// <summary>Hands a fixed distance to the function as a float.</summary>
            WeightValues CalculateWeights(WeightFunctionBase& weightFunction) override
            {
                return weightFunction.CalculateFloat(5.0f);
            }

        public:
            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "HostRangeConsideration";
            }
        };

        /// <summary>A game-defined consideration with nothing of its own to load, which reports neutral values.</summary>
        class HostReadyConsideration final : public ConsiderationBase
        {
        private:
            // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first
            // time one is read.
            struct StaticFields;

            // Port only: the shared StaticFields.
            static const StaticFields& GetStaticFields();

        public:
            /// <summary>Describes the consideration for the test that registers it.</summary>
            static const ComponentDescription& Description();

            /// <inheritdoc />
            void Calculate() override
            {
                SetWeights(WeightValues::Neutral);
            }

            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "HostReadyConsideration";
            }
        };

        /// <summary>A game-defined group, which passes its option to each consideration it holds.</summary>
        class HostGroupConsideration final : public ConsiderationBase
        {
        private:
            // Port: the group owns the considerations it holds.
            std::vector<std::unique_ptr<ConsiderationBase>> _held;

        public:
            /// <summary>Creates a group holding the given considerations.</summary>
            explicit HostGroupConsideration(std::vector<std::unique_ptr<ConsiderationBase>> held)
            {
                _held = std::move(held);
            }

            /// <inheritdoc />
            void Calculate() override
            {
                SetWeights(WeightValues::Neutral);
            }

        protected:
            /// <summary>Attaches each consideration this group holds to the option this group was attached to.</summary>
            void OnAttach(OptionBase& option) override
            {
                for (const std::unique_ptr<ConsiderationBase>& held : _held)
                {
                    AttachChild(*held, option);
                }
            }

        public:
            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "HostGroupConsideration";
            }
        };

        /// <summary>
        ///     A game-defined group built on the group base, which allows its option when any consideration it holds does,
        ///     ignoring a held consideration that vetoes.
        /// </summary>
        class HostAnyOfConsideration final : public GroupConsiderationBase
        {
        private:
            // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first
            // time one is read.
            struct StaticFields;

            // Port only: the shared StaticFields.
            static const StaticFields& GetStaticFields();

            static const DescriptionBuilder& Builder();

            /// <summary>Describes the optional VetoWhenNoneAllow attribute OnGroupInit reads by.</summary>
            static const AttributeDescription& VetoWhenNoneAllowAttribute();

        public:
            /// <summary>Describes the group for the test that registers it, the Consideration slot its base reads and one attribute.</summary>
            static const ComponentDescription& Description();

            /// <summary>Whether the group vetoes its option when no consideration it holds allows it, as loaded.</summary>
            bool GetVetoWhenNoneAllow() const
            {
                return _vetoWhenNoneAllow;
            }

        private:
            /// <summary>Whether the group vetoes its option when no consideration it holds allows it, as loaded.</summary>
            void SetVetoWhenNoneAllow(bool value)
            {
                _vetoWhenNoneAllow = value;
            }

        protected:
            /// <summary>Takes an optional VetoWhenNoneAllow attribute.</summary>
            bool OnGroupInit(AiCreationData& creationData) override
            {
                SpecificationNode& node = creationData.GetNode();

                if (node.HasAttribute(VetoWhenNoneAllowAttribute().GetName()))
                {
                    // Port only: the local the C# declares inside the call as out bool vetoWhenNoneAllow.
                    bool vetoWhenNoneAllow = false;

                    if (!node.ReadBool(VetoWhenNoneAllowAttribute().GetName(), vetoWhenNoneAllow))
                    {
                        return false;
                    }

                    SetVetoWhenNoneAllow(vetoWhenNoneAllow);
                }

                return true;
            }

            /// <summary>
            ///     Combines the considerations that allow the option by the library's standard rule. When none allows it, the
            ///     group vetoes or reports neutral values as VetoWhenNoneAllow says.
            /// </summary>
            WeightValues CombineWeights() override
            {
                float addend = 0.0f;
                float multiplier = 1.0f;
                float rank = WeightValues::NoRank;
                bool anyAllows = false;

                for (int index = 0; index < static_cast<int>(GetConsiderations().size()); index++)
                {
                    WeightValues weights = GetConsiderations()[static_cast<std::size_t>(index)]->GetWeights();

                    if (weights.GetMultiplier() <= 0.0f)
                    {
                        continue;
                    }

                    anyAllows = true;
                    addend += weights.GetAddend();
                    multiplier *= weights.GetMultiplier();
                    rank = Porting::Max(rank, weights.GetRank());
                }

                if (anyAllows)
                {
                    return WeightValues(addend, multiplier, rank);
                }

                return GetVetoWhenNoneAllow() ? WeightValues::Vetoed : WeightValues::Neutral;
            }

        public:
            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "HostAnyOfConsideration";
            }

        private:
            // Backing field of the auto-property above.
            bool _vetoWhenNoneAllow = true;
        };

        /// <summary>A game-defined weight function with nothing of its own to load, which answers a float with neutral values.</summary>
        class HostSteadyWeightFunction final : public WeightFunctionBase
        {
        private:
            // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first
            // time one is read.
            struct StaticFields;

            // Port only: the shared StaticFields.
            static const StaticFields& GetStaticFields();

        public:
            /// <summary>Describes the function for the test that registers it.</summary>
            static const ComponentDescription& Description();

            /// <inheritdoc />
            bool ConvertsFloat() const override
            {
                return true;
            }

            /// <inheritdoc />
            WeightValues CalculateFloat([[maybe_unused]] float value) override
            {
                return WeightValues::Neutral;
            }

            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "HostSteadyWeightFunction";
            }
        };

        /// <summary>A game-defined target with nothing of its own to load, which reports the world's origin.</summary>
        class HostOriginTarget final : public TargetBase
        {
        private:
            // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first
            // time one is read.
            struct StaticFields;

            // Port only: the shared StaticFields.
            static const StaticFields& GetStaticFields();

        public:
            /// <summary>Describes the target for the test that registers it.</summary>
            static const ComponentDescription& Description();

            /// <inheritdoc />
            bool TryGetPosition(Vector3& position) override
            {
                position = Vector3::Zero;
                return true;
            }

            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "HostOriginTarget";
            }
        };

        /// <summary>A game-defined action with nothing of its own to load, which records the name it was loaded under.</summary>
        class HostStepAction final : public ActionBase
        {
        private:
            // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first
            // time one is read.
            struct StaticFields;

            // Port only: the shared StaticFields.
            static const StaticFields& GetStaticFields();

        public:
            /// <summary>Describes the action for the test that registers it, the Name every action reads and nothing more.</summary>
            static const ComponentDescription& Description();

        private:
            std::vector<std::string>& _selections;

        public:
            /// <summary>Creates an action for the factories to build, appending each selection to the given list.</summary>
            /// <remarks>Port: the host owns the list, and keeps it alive longer than the action.</remarks>
            explicit HostStepAction(std::vector<std::string>& selections) : _selections(selections)
            {
            }

            /// <inheritdoc />
            bool IsDone() const override
            {
                return true;
            }

        protected:
            /// <summary>Records the action's name.</summary>
            void OnSelect() override
            {
                _selections.push_back(GetName().GetText());
            }

        public:
            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "HostStepAction";
            }
        };

        /// <summary>A game-defined weight function, neutral up to a range and a veto beyond it.</summary>
        class HostRangeWeightFunction final : public WeightFunctionBase
        {
        private:
            float _range;

        public:
            explicit HostRangeWeightFunction(float range)
            {
                _range = range;
            }

            /// <inheritdoc />
            bool ConvertsFloat() const override
            {
                return true;
            }

        protected:
            /// <summary>Reports failure, since this function is assembled rather than loaded.</summary>
            bool OnInit([[maybe_unused]] AiCreationData& creationData) override
            {
                return false;
            }

        public:
            /// <summary>Neutral at or inside the range, a veto beyond it.</summary>
            WeightValues CalculateFloat(float value) override
            {
                return value <= _range ? WeightValues::Neutral : WeightValues::Vetoed;
            }

            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "HostRangeWeightFunction";
            }
        };

        std::unique_ptr<std::vector<std::string>> _selections;
        // Port: the option owns the consideration, and the fixture keeps a pointer to set it.
        HostDistanceConsideration* _distance = nullptr;
        std::unique_ptr<RuleBasedReasoner> _reasoner;
    };

    // Port only: the members of each nested class's StaticFields in C# order, each defined from the ones before it.
    struct GameDefinedConsiderationHostSpec::HostRangeConsideration::StaticFields
    {
        ComponentDescription Description =
            DescriptionBuilder(ConceptualAbstraction::Considerations, "Weighs a fixed distance.")
                .Add(WeightFunctionSlot())
                .Build();
    };

    const GameDefinedConsiderationHostSpec::HostRangeConsideration::StaticFields&
    GameDefinedConsiderationHostSpec::HostRangeConsideration::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const ComponentDescription& GameDefinedConsiderationHostSpec::HostRangeConsideration::Description()
    {
        return GetStaticFields().Description;
    }

    struct GameDefinedConsiderationHostSpec::HostReadyConsideration::StaticFields
    {
        ComponentDescription Description =
            DescriptionBuilder(ConceptualAbstraction::Considerations, "Reports neutral values.").Build();
    };

    const GameDefinedConsiderationHostSpec::HostReadyConsideration::StaticFields&
    GameDefinedConsiderationHostSpec::HostReadyConsideration::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const ComponentDescription& GameDefinedConsiderationHostSpec::HostReadyConsideration::Description()
    {
        return GetStaticFields().Description;
    }

    struct GameDefinedConsiderationHostSpec::HostAnyOfConsideration::StaticFields
    {
        // Port: the builder is moved out of the chain, since it is never copied.
        DescriptionBuilder Builder = std::move(
            DescriptionBuilder(ConceptualAbstraction::Considerations,
                               "Allows its option when any consideration it holds does.")
                .Add(ConsiderationSlot()));

        AttributeDescription VetoWhenNoneAllowAttribute = Builder.Optional(
            "VetoWhenNoneAllow", AttributeKind::Bool, "true",
            "Whether the group vetoes its option when no consideration it holds allows it.");

        ComponentDescription Description = Builder.Build();
    };

    const GameDefinedConsiderationHostSpec::HostAnyOfConsideration::StaticFields&
    GameDefinedConsiderationHostSpec::HostAnyOfConsideration::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& GameDefinedConsiderationHostSpec::HostAnyOfConsideration::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& GameDefinedConsiderationHostSpec::HostAnyOfConsideration::VetoWhenNoneAllowAttribute()
    {
        return GetStaticFields().VetoWhenNoneAllowAttribute;
    }

    const ComponentDescription& GameDefinedConsiderationHostSpec::HostAnyOfConsideration::Description()
    {
        return GetStaticFields().Description;
    }

    struct GameDefinedConsiderationHostSpec::HostSteadyWeightFunction::StaticFields
    {
        ComponentDescription Description =
            DescriptionBuilder(ConceptualAbstraction::WeightFunctions, "Answers any float with neutral values.").Build();
    };

    const GameDefinedConsiderationHostSpec::HostSteadyWeightFunction::StaticFields&
    GameDefinedConsiderationHostSpec::HostSteadyWeightFunction::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const ComponentDescription& GameDefinedConsiderationHostSpec::HostSteadyWeightFunction::Description()
    {
        return GetStaticFields().Description;
    }

    struct GameDefinedConsiderationHostSpec::HostOriginTarget::StaticFields
    {
        ComponentDescription Description =
            DescriptionBuilder(ConceptualAbstraction::Targets, "The world's origin.").Build();
    };

    const GameDefinedConsiderationHostSpec::HostOriginTarget::StaticFields&
    GameDefinedConsiderationHostSpec::HostOriginTarget::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const ComponentDescription& GameDefinedConsiderationHostSpec::HostOriginTarget::Description()
    {
        return GetStaticFields().Description;
    }

    struct GameDefinedConsiderationHostSpec::HostStepAction::StaticFields
    {
        ComponentDescription Description =
            DescriptionBuilder(ConceptualAbstraction::Actions, "Records the selection it receives.")
                .Add(NameAttribute())
                .Build();
    };

    const GameDefinedConsiderationHostSpec::HostStepAction::StaticFields&
    GameDefinedConsiderationHostSpec::HostStepAction::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const ComponentDescription& GameDefinedConsiderationHostSpec::HostStepAction::Description()
    {
        return GetStaticFields().Description;
    }

    TEST_SUITE("GameDefinedConsiderationHostSpec")
    {
        TEST_CASE_FIXTURE(GameDefinedConsiderationHostSpec, "SelectsThroughAGameDefinedWeightFunction")
        {
            _distance->SetDistance(5.0f);

            _reasoner->Update();

            CHECK_MESSAGE((*_selections == std::vector<std::string>{"Close"}),
                          "inside the range the function reports neutral");
        }

        TEST_CASE_FIXTURE(GameDefinedConsiderationHostSpec, "VetoesThroughAGameDefinedWeightFunction")
        {
            _distance->SetDistance(50.0f);

            _reasoner->Update();

            CHECK_MESSAGE((*_selections == std::vector<std::string>{"Stand"}), "outside the range the function vetoes");
        }

        TEST_CASE_FIXTURE(GameDefinedConsiderationHostSpec, "SelectsAnOptionBuiltFromComponentsThatWriteNoOnInit")
        {
            std::vector<std::string> selections;

            FactorySet factories;
            factories.GetConsiderations().Register(
                "Ready", []() -> std::unique_ptr<ConsiderationBase> { return std::make_unique<HostReadyConsideration>(); },
                HostReadyConsideration::Description());
            factories.GetWeightFunctions().Register(
                "Steady",
                []() -> std::unique_ptr<WeightFunctionBase> { return std::make_unique<HostSteadyWeightFunction>(); },
                HostSteadyWeightFunction::Description());
            factories.GetTargets().Register(
                "Origin", []() -> std::unique_ptr<TargetBase> { return std::make_unique<HostOriginTarget>(); },
                HostOriginTarget::Description());
            factories.GetActions().Register(
                "Step", [&selections]() -> std::unique_ptr<ActionBase>
                { return std::make_unique<HostStepAction>(selections); },
                HostStepAction::Description());

            // Port only: the sink the string table held before the loader points it at its own, put back when the test
            // ends, here and below.
            StandingStringTableSink standingSink;

            // Port: the time source the C# makes inline is a named local, since the loader and the brain refer to it, here
            // and below.
            ManualTimeSource timeSource;
            GaiaLoader loader(factories, timeSource);

            // Each of the four game types takes no attributes and no children of its own, so none writes an OnInit and the
            // default on each base carries the load. The shipped Distance consideration is what puts the game's weight
            // function and targets under a loaded parent.
            const std::string_view configurationText =
                "<Brain>\n"
                "    <Reasoner Type=\"RuleBased\">\n"
                "        <Option Type=\"ConsiderationAndAction\" Name=\"Advance\">\n"
                "            <Consideration Type=\"Ready\"/>\n"
                "            <Consideration Type=\"Distance\">\n"
                "                <From Type=\"Origin\"/>\n"
                "                <To Type=\"Origin\"/>\n"
                "                <WeightFunction Type=\"Steady\"/>\n"
                "            </Consideration>\n"
                "            <Action Type=\"Step\" Name=\"Advance\"/>\n"
                "        </Option>\n"
                "    </Reasoner>\n"
                "</Brain>";

            // Port: the brain the C# declares inside the call as out Brain? brain is a named local declared before it,
            // here and below, and an assert outside Assert.Multiple, which ends the C# test when it fails, is a REQUIRE.
            std::unique_ptr<Brain> brain;
            REQUIRE(loader.TryLoadBrain(configurationText, "defaults.xml", brain) == true);

            brain->Enable();
            brain->Update();

            CHECK_MESSAGE((selections == std::vector<std::string>{"Advance"}),
                          "the loaded components leave the option eligible and run its action");
        }

        TEST_CASE_FIXTURE(GameDefinedConsiderationHostSpec, "RefusesAChildOfAComponentThatWritesNoOnInit")
        {
            ListLogSink logSink;

            FactorySet factories;
            factories.GetConsiderations().Register(
                "Ready", []() -> std::unique_ptr<ConsiderationBase> { return std::make_unique<HostReadyConsideration>(); },
                HostReadyConsideration::Description());

            StandingStringTableSink standingSink;

            ManualTimeSource timeSource;
            // Port: the named argument logSink: is written positionally, after the default before it.
            GaiaLoader loader(factories, timeSource, nullptr, &logSink);

            // The consideration writes no OnInit and describes no slot, so the factory refuses the Extra element before the
            // base's default OnInit runs.
            const std::string_view configurationText =
                "<Brain>\n"
                "    <Reasoner Type=\"RuleBased\">\n"
                "        <Option Type=\"ConsiderationAndAction\" Name=\"Advance\">\n"
                "            <Consideration Type=\"Ready\">\n"
                "                <Extra/>\n"
                "            </Consideration>\n"
                "        </Option>\n"
                "    </Reasoner>\n"
                "</Brain>";

            // Port only: the brain the C# discards as out Brain? _.
            std::unique_ptr<Brain> discarded;
            bool isLoaded = loader.TryLoadBrain(configurationText, "defaults.xml", discarded);

            // Port: Has.Member is a search of the errors.
            std::vector<std::string> errors = logSink.GetErrors();

            CHECK(isLoaded == false);
            CHECK(std::find(errors.begin(), errors.end(),
                            "Error defaults.xml Line 5, the Consideration element does not take Extra elements") !=
                  errors.end());
        }

        TEST_CASE_FIXTURE(GameDefinedConsiderationHostSpec,
                          "LoadsAGameWeightedConsiderationThroughTheWeightFunctionSlotItsBaseReads")
        {
            ListLogSink logSink;

            FactorySet factories;
            factories.GetConsiderations().Register(
                "Range", []() -> std::unique_ptr<ConsiderationBase> { return std::make_unique<HostRangeConsideration>(); },
                HostRangeConsideration::Description());

            StandingStringTableSink standingSink;

            // A master is supplied so the loader reports no rolled seed into the sink the test reads.
            // Port: the master the C# makes inline is a named local as well, here and below.
            ManualTimeSource timeSource;
            FixedRandomSource masterSource(0.0f);
            GaiaLoader loader(factories, timeSource, &masterSource, &logSink);

            // The consideration adds the slot its base reads to its own description, so the WeightFunction child is one
            // the factory allows and the base's minimum of one is met.
            const std::string_view configurationText =
                "<Brain>\n"
                "    <Reasoner Type=\"RuleBased\">\n"
                "        <Option Type=\"ConsiderationAndAction\" Name=\"Advance\">\n"
                "            <Consideration Type=\"Range\">\n"
                "                <WeightFunction Type=\"Constant\" Addend=\"2\"/>\n"
                "            </Consideration>\n"
                "        </Option>\n"
                "    </Reasoner>\n"
                "</Brain>";

            std::unique_ptr<Brain> brain;
            bool isLoaded = loader.TryLoadBrain(configurationText, "range.xml", brain);

            CHECK(isLoaded == true);
            CHECK(logSink.GetEntries().empty());

            // Port: the cast is static, since the port has no RTTI and the factory made a HostRangeConsideration. The C#
            // fails inside Assert.Multiple at a null brain or root reasoner, a missing option or consideration, or one of
            // another type, so the cast is taken only when each is there, and the check fails without one.
            HostRangeConsideration* loaded =
                brain != nullptr && brain->GetRootReasoner() != nullptr &&
                        brain->GetRootReasoner()->GetOptions().size() > 0 &&
                        brain->GetRootReasoner()->GetOptions()[0]->GetConsiderations().size() > 0 &&
                        brain->GetRootReasoner()->GetOptions()[0]->GetConsiderations()[0]->GetTypeName() ==
                            "HostRangeConsideration"
                    ? static_cast<HostRangeConsideration*>(
                          brain->GetRootReasoner()->GetOptions()[0]->GetConsiderations()[0].get())
                    : nullptr;

            // Port: Is.InstanceOf is the type name, since the port has no RTTI.
            CHECK((loaded != nullptr && loaded->GetWeightFunction() != nullptr &&
                   loaded->GetWeightFunction()->GetTypeName() == "ConstantWeightFunction"));
        }

        TEST_CASE_FIXTURE(GameDefinedConsiderationHostSpec, "PassesItsOptionToTheConsiderationsAGameGroupHolds")
        {
            // Port: the group owns what it holds, and the test keeps a reference to each to read it. The list the C#
            // writes inline is a named local filled in the same order, since a braced list cannot hold std::unique_ptr.
            std::unique_ptr<HostReadyConsideration> ownedFirstHeld = std::make_unique<HostReadyConsideration>();
            HostReadyConsideration& firstHeld = *ownedFirstHeld;
            std::unique_ptr<HostReadyConsideration> ownedSecondHeld = std::make_unique<HostReadyConsideration>();
            HostReadyConsideration& secondHeld = *ownedSecondHeld;
            std::vector<std::unique_ptr<ConsiderationBase>> heldList;
            heldList.push_back(std::move(ownedFirstHeld));
            heldList.push_back(std::move(ownedSecondHeld));
            std::unique_ptr<HostGroupConsideration> group = std::make_unique<HostGroupConsideration>(std::move(heldList));
            ConsiderationAndActionOption patrol("Patrol");

            patrol.AddConsideration(std::move(group));

            CHECK(firstHeld.GetOption() == &patrol);
            CHECK(secondHeld.GetOption() == &patrol);
        }

        TEST_CASE_FIXTURE(GameDefinedConsiderationHostSpec, "PassesItsOptionThroughAGameGroupHeldByAnother")
        {
            // Port: each group owns what it holds, and the test keeps a reference to the innermost to read it.
            std::unique_ptr<HostReadyConsideration> ownedHeld = std::make_unique<HostReadyConsideration>();
            HostReadyConsideration& held = *ownedHeld;
            std::vector<std::unique_ptr<ConsiderationBase>> innerList;
            innerList.push_back(std::move(ownedHeld));
            std::unique_ptr<HostGroupConsideration> inner = std::make_unique<HostGroupConsideration>(std::move(innerList));
            std::vector<std::unique_ptr<ConsiderationBase>> outerList;
            outerList.push_back(std::move(inner));
            std::unique_ptr<HostGroupConsideration> outer = std::make_unique<HostGroupConsideration>(std::move(outerList));
            ConsiderationAndActionOption patrol("Patrol");

            patrol.AddConsideration(std::move(outer));

            CHECK(held.GetOption() == &patrol);
        }

        TEST_CASE_FIXTURE(GameDefinedConsiderationHostSpec, "LoadsAGameGroupThatDerivesTheGroupBase")
        {
            ListLogSink logSink;

            FactorySet factories;
            factories.GetConsiderations().Register(
                "AnyOf", []() -> std::unique_ptr<ConsiderationBase> { return std::make_unique<HostAnyOfConsideration>(); },
                HostAnyOfConsideration::Description());

            StandingStringTableSink standingSink;

            // A master is supplied so the loader reports no rolled seed into the sink the test reads.
            ManualTimeSource timeSource;
            FixedRandomSource masterSource(0.0f);
            GaiaLoader loader(factories, timeSource, &masterSource, &logSink);

            // The group's rule skips the vetoing first Tuning, so the option weighs the second Tuning's addend of 3.
            // The shipped group's rule would weigh 0, and a default Tuning beside the group would make it 4.
            const std::string_view configurationText =
                "<Brain>\n"
                "    <Reasoner Type=\"RuleBased\">\n"
                "        <Option Type=\"ConsiderationAndAction\" Name=\"Threatened\">\n"
                "            <Consideration Type=\"AnyOf\" VetoWhenNoneAllow=\"false\">\n"
                "                <Consideration Type=\"Tuning\" Addend=\"2\" Multiplier=\"0\"/>\n"
                "                <Consideration Type=\"Tuning\" Addend=\"3\"/>\n"
                "            </Consideration>\n"
                "        </Option>\n"
                "    </Reasoner>\n"
                "</Brain>";

            std::unique_ptr<Brain> brain;
            bool isLoaded = loader.TryLoadBrain(configurationText, "threats.xml", brain);

            REQUIRE(isLoaded == true);
            REQUIRE(logSink.GetEntries().empty());

            brain->Enable();
            brain->Update();

            OptionBase& threatened = *brain->GetRootReasoner()->GetOptions()[0];
            // Port: the cast is static, since the port has no RTTI and the factory made a HostAnyOfConsideration.
            HostAnyOfConsideration& group = static_cast<HostAnyOfConsideration&>(*threatened.GetConsiderations()[0]);

            CHECK_MESSAGE(group.GetVetoWhenNoneAllow() == false, "the group read its own attribute");
            CHECK(group.GetConsiderations()[0]->GetOption() == &threatened);
            CHECK(group.GetConsiderations()[1]->GetOption() == &threatened);
            CHECK_MESSAGE(threatened.GetConsiderations().size() == 1, "no default Tuning beside the group");
            CHECK_MESSAGE(threatened.GetWeight() == 3.0f, "the group allows the option through the Tuning that allows it");
        }
    }
}
