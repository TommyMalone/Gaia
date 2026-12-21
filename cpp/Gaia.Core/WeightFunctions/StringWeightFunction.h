#pragma once

#include <string_view>
#include <unordered_map>

#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Factories/SlotDescription.h"
#include "Strings/AiString.h"
#include "WeightFunctions/WeightFunctionBase.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::WeightFunctions
{
    /// <summary>
    ///     Matches the input against a set of configured strings and reports the weight values belonging to the one it
    ///     matched, or DefaultWeights if it matched none.
    /// </summary>
    /// <remarks>
    ///     Used by considerations that read a named string out of a data store, such as one that vetoes unless the side
    ///     it reads is "Enemy". Matching ignores case, because an <see cref="AiString" /> is hashed from its lower cased text.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.2</seealso>
    class StringWeightFunction final : public WeightFunctionBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& EntryBuilder();

        static const Factories::AttributeDescription& TextAttribute();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::SlotDescription& EntrySlot();

        static const Factories::SlotDescription& DefaultSlot();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

    private:
        std::unordered_map<Strings::AiString, WeightValues> _entries;

    public:
        // Internal to the library.
        /// <summary>Creates a function with no entries that reports Neutral for every input until a configuration loads.</summary>
        StringWeightFunction();

        // Internal to the library.
        /// <summary>Creates a function with no entries that reports the given values for every input.</summary>
        explicit StringWeightFunction(WeightValues defaultWeights);

        /// <summary>The weight values to report for an input matching no entry.</summary>
        WeightValues GetDefaultWeights() const;

        // Internal to the library.
        /// <summary>The weight values to report for an input matching no entry.</summary>
        void SetDefaultWeights(WeightValues value);

        /// <inheritdoc />
        bool ConvertsString() const override;

        // Internal to the library.
        /// <summary>Adds an entry, replacing any entry already configured for the same string.</summary>
        void AddEntry(Strings::AiString value, WeightValues weights);

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

    public:
        /// <inheritdoc />
        WeightValues CalculateString(Strings::AiString value) override;

    private:
        // Backing fields of the auto-properties above.
        WeightValues _defaultWeights;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
