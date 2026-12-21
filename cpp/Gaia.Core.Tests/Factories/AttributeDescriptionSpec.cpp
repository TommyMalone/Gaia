#include <doctest.h>

#include <Actions/SubreasonerCompletion.h>
#include <DataStores/DataStoreValueType.h>
#include <Factories/AttributeDescription.h>
#include <Factories/AttributeKind.h>
#include <Helpers/AssertRecorder.h>
#include <Helpers/SpecSupport.h>
#include <Strings/AiString.h>

#include <string>

namespace Gaia::Core::Tests::Factories
{
    using Gaia::Core::Actions::SubreasonerCompletion;
    using Gaia::Core::DataStores::DataStoreValueType;
    using Gaia::Core::Factories::AttributeDescription;
    using Gaia::Core::Factories::AttributeKind;
    using Gaia::Core::Strings::AiString;
    using Helpers::StringList;

    /// <summary>Covers <see cref="AttributeDescription" />, the one thing its constructor refuses and the copy it makes.</summary>
    /// <remarks>
    ///     What the shipped descriptions say is covered in DescriptionSpec. A caller that names an attribute without a
    ///     <see cref="DescriptionBuilder" /> writes the name and the spelling separately, so the constructor is what keeps the
    ///     two from disagreeing.
    /// </remarks>
    TEST_SUITE("AttributeDescriptionSpec")
    {
        TEST_CASE("RefusesASpellingThatDoesNotSpellTheName")
        {
            AiString name = "Duration";

            CHECK_ASSERTS(AttributeDescription::Required(name, "Durration", AttributeKind::Float, "How long to wait."));
        }

        TEST_CASE("TakesASpellingInAnotherCasingOfTheName")
        {
            // An AiString lower cases its text before hashing, so a spelling that differs from the name only in casing
            // passes the constructor's check and is kept as written.
            AiString name = "duration";

            AttributeDescription described =
                AttributeDescription::Required(name, "Duration", AttributeKind::Float, "How long to wait.");

            CHECK(described.GetName() == name);
            CHECK(described.GetSpelling() == "Duration");
        }

        TEST_CASE("DescribesAnEnumerationFromTheNamesItIsGiven")
        {
            // The choices are kept as given, in the given order, for a kind whose names no enumeration type lists, such
            // as the two blackboards a Store attribute picks between.
            AttributeDescription store = AttributeDescription::Enumeration("Store", "Store", StringList{"Brain", "World"},
                                                                           "Brain", "Which blackboard holds the value.");

            CHECK(store.GetKind() == AttributeKind::Enumeration);
            CHECK(store.GetChoices().value_or(StringList()) == StringList{"Brain", "World"});
            CHECK(store.GetDefaultText().value_or("") == "Brain");
            CHECK(store.IsRequired() == false);
            CHECK_FALSE(store.GetVariableKind().has_value());
        }

        TEST_CASE("IsRequiredOnlyWhenBuiltByRequiredOrVariableName")
        {
            AttributeDescription required =
                AttributeDescription::Required("Duration", "Duration", AttributeKind::Float, "How long to wait.");
            AttributeDescription optional =
                AttributeDescription::Optional("Duration", "Duration", AttributeKind::Float, "2", "How long to wait.");
            // Port: nameof(SubreasonerCompletion.X) is ToString(SubreasonerCompletion::X) here and below.
            AttributeDescription enumeration = AttributeDescription::Enumeration<SubreasonerCompletion>(
                "DoneWhen", "DoneWhen", ToString(SubreasonerCompletion::SelectedOptionDone),
                "When the action reports done.");
            AttributeDescription variableName = AttributeDescription::VariableName(
                "Variable", "Variable", DataStoreValueType::Float, "The stored value to read.");

            CHECK_MESSAGE(required.IsRequired() == true, "Required");
            CHECK_MESSAGE(optional.IsRequired() == false, "Optional");
            CHECK_MESSAGE(enumeration.IsRequired() == false, "Enumeration");
            CHECK_MESSAGE(variableName.IsRequired() == true, "VariableName");
        }

        TEST_CASE("CopiesItselfWithAnotherDefaultAndEveryOtherFieldKept")
        {
            AttributeDescription doneWhen = AttributeDescription::Enumeration<SubreasonerCompletion>(
                "DoneWhen", "DoneWhen", ToString(SubreasonerCompletion::SelectedOptionDone),
                "When the action reports done.");

            AttributeDescription copy = doneWhen.WithDefault(ToString(SubreasonerCompletion::ReasonerDone));

            CHECK(copy.GetDefaultText().value_or("") == ToString(SubreasonerCompletion::ReasonerDone));
            CHECK_MESSAGE(doneWhen.GetDefaultText().value_or("") == ToString(SubreasonerCompletion::SelectedOptionDone),
                          "the original keeps the default it was made with");
            CHECK(copy.GetName() == doneWhen.GetName());
            CHECK(copy.GetSpelling() == doneWhen.GetSpelling());
            CHECK(copy.GetKind() == doneWhen.GetKind());
            CHECK(copy.IsRequired() == doneWhen.IsRequired());
            CHECK(copy.GetSummary() == doneWhen.GetSummary());
            CHECK(copy.GetChoices() == doneWhen.GetChoices());
            CHECK(copy.GetVariableKind() == doneWhen.GetVariableKind());
        }
    }
}
