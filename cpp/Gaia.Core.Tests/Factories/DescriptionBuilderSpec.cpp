#include <doctest.h>

#include <DataStores/DataStoreValueType.h>
#include <Factories/AttributeDescription.h>
#include <Factories/AttributeKind.h>
#include <Factories/ComponentDescription.h>
#include <Factories/ConceptualAbstraction.h>
#include <Factories/DescriptionBuilder.h>
#include <Factories/SlotDescription.h>
#include <Helpers/AssertRecorder.h>
#include <Helpers/SameDescription.h>
#include <Strings/AiString.h>

#include <memory>

namespace Gaia::Core::Tests::Factories
{
    using Gaia::Core::DataStores::DataStoreValueType;
    using Gaia::Core::Factories::AttributeDescription;
    using Gaia::Core::Factories::AttributeKind;
    using Gaia::Core::Factories::ComponentDescription;
    using Gaia::Core::Factories::ConceptualAbstraction;
    using Gaia::Core::Factories::DescriptionBuilder;
    using Gaia::Core::Factories::SlotDescription;
    using Gaia::Core::Strings::AiString;
    using Helpers::IsSameAttribute;

    /// <summary>Covers <see cref="DescriptionBuilder" />, the tie between a component's name fields and its description.</summary>
    /// <remarks>
    ///     A component declares its attribute and slot fields through a builder, and its description is what the
    ///     builder's Build returns, apart from TuningConsideration and ConstantWeightFunction, whose descriptions list the
    ///     attributes WeightValues holds. What is asserted here is that the description holds what was made through the
    ///     builder, in the order it was made, and that a builder which has handed its description out takes nothing more.
    /// </remarks>
    class DescriptionBuilderSpec
    {
    public:
        DescriptionBuilderSpec()
        {
            StartADescription();
        }

        void StartADescription()
        {
            _builder = std::make_unique<DescriptionBuilder>(ConceptualAbstraction::Regions, "A ball.");
        }

    protected:
        std::unique_ptr<DescriptionBuilder> _builder;
    };

    TEST_SUITE("DescriptionBuilderSpec")
    {
        TEST_CASE_FIXTURE(DescriptionBuilderSpec, "HoldsTheAttributesItMadeInTheOrderItMadeThem")
        {
            _builder->Optional("Origin", AttributeKind::Vector3, "(0, 0, 0)", "Where the middle is.");
            _builder->Required("Radius", AttributeKind::Float, "How far it reaches.");

            ComponentDescription description = _builder->Build();

            CHECK(description.GetAttributes()[0].GetSpelling() == "Origin");
            CHECK(description.GetAttributes()[1].GetSpelling() == "Radius");
            CHECK(description.GetAttributes().size() == 2);
        }

        TEST_CASE_FIXTURE(DescriptionBuilderSpec, "HoldsTheSlotsItMadeInTheOrderItMadeThem")
        {
            _builder->Slot("OriginTarget", ConceptualAbstraction::Targets, 0, 1);
            // Port: the inline description is a named local, made where the C# makes it, since the slot points at it and
            // the builder refuses one made for the call alone.
            ComponentDescription corner = DescriptionBuilder("One corner.").Build();
            _builder->Slot("Corner", corner, 3, SlotDescription::Unbounded);

            ComponentDescription description = _builder->Build();

            CHECK(description.GetSlots()[0].GetSpelling() == "OriginTarget");
            CHECK(description.GetSlots()[1].GetSpelling() == "Corner");
            CHECK(description.GetSlots().size() == 2);
        }

        TEST_CASE_FIXTURE(DescriptionBuilderSpec, "MakesTheNameAComponentReadsByFromTheSpelling")
        {
            AttributeDescription radius = _builder->Required("Radius", AttributeKind::Float, "How far it reaches.");

            CHECK(radius.GetName() == AiString("Radius"));
        }

        TEST_CASE_FIXTURE(DescriptionBuilderSpec, "HandsBackTheAttributeItMadeForTheFieldThatNamesIt")
        {
            AttributeDescription variable =
                _builder->VariableName("Variable", DataStoreValueType::Float, "The name of the value to read.");

            CHECK(variable.GetKind() == AttributeKind::VariableName);
            CHECK(variable.GetVariableKind() == DataStoreValueType::Float);
            // Port: Is.SameAs is every field the same, since the builder hands back a copy.
            CHECK(IsSameAttribute(_builder->Build().GetAttributes()[0], variable));
        }

        TEST_CASE_FIXTURE(DescriptionBuilderSpec, "KeepsAPieceAnotherTypeOwnsAmongItsOwn")
        {
            AttributeDescription shared = AttributeDescription::Optional("Store", "Store", AttributeKind::String, "Brain",
                                                                         "Which blackboard holds the value.");

            _builder->Required("Radius", AttributeKind::Float, "How far it reaches.");
            _builder->Add(shared);

            ComponentDescription description = _builder->Build();

            // Port: Is.SameAs is every field the same, since the description holds a copy.
            CHECK(IsSameAttribute(description.GetAttributes()[1], shared));
            CHECK(description.GetAttributes().size() == 2);
        }

        TEST_CASE_FIXTURE(DescriptionBuilderSpec, "CarriesTheAbstractionAndSummaryItWasStartedWith")
        {
            ComponentDescription description = _builder->Build();

            CHECK(description.GetAbstraction() == ConceptualAbstraction::Regions);
            CHECK(description.GetSummary() == "A ball.");
        }

        TEST_CASE_FIXTURE(DescriptionBuilderSpec, "DescribesAStructuralElementUnderNoAbstraction")
        {
            DescriptionBuilder keyframe("One point on the curve.");

            CHECK_FALSE(keyframe.Build().GetAbstraction().has_value());
        }

        TEST_CASE_FIXTURE(DescriptionBuilderSpec, "RefusesToBuildASecondDescription")
        {
            _builder->Build();

            CHECK_ASSERTS(_builder->Build());
        }

        TEST_CASE_FIXTURE(DescriptionBuilderSpec, "RefusesAnAttributeAfterItsDescriptionIsBuilt")
        {
            _builder->Build();

            CHECK_ASSERTS(_builder->Required("Radius", AttributeKind::Float, "How far it reaches."));
        }

        TEST_CASE_FIXTURE(DescriptionBuilderSpec, "RefusesASlotAfterItsDescriptionIsBuilt")
        {
            _builder->Build();

            CHECK_ASSERTS(_builder->Slot("OriginTarget", ConceptualAbstraction::Targets, 0, 1));
        }

        TEST_CASE_FIXTURE(DescriptionBuilderSpec, "RefusesASharedPieceAfterItsDescriptionIsBuilt")
        {
            AttributeDescription shared = AttributeDescription::Optional("Store", "Store", AttributeKind::String, "Brain",
                                                                         "Which blackboard holds the value.");

            _builder->Build();

            CHECK_ASSERTS(_builder->Add(shared));
        }
    }
}
