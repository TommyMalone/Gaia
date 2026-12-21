#include <doctest.h>

#include <Factories/ConceptualAbstraction.h>
#include <Factories/SlotDescription.h>
#include <Helpers/AssertRecorder.h>
#include <Strings/AiString.h>

namespace Gaia::Core::Tests::Factories
{
    using Gaia::Core::Factories::ConceptualAbstraction;
    using Gaia::Core::Factories::SlotDescription;
    using Gaia::Core::Strings::AiString;

    /// <summary>Covers <see cref="SlotDescription" />, the one thing its constructors refuse.</summary>
    /// <remarks>What the shipped slots say is covered in DescriptionSpec.</remarks>
    TEST_SUITE("SlotDescriptionSpec")
    {
        TEST_CASE("RefusesASpellingThatDoesNotSpellTheName")
        {
            AiString name = "Reasoner";

            CHECK_ASSERTS(SlotDescription(name, "Reasoners", ConceptualAbstraction::Reasoners, 1, 1));
        }
    }
}
