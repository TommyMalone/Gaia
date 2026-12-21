#pragma once

#include <memory>
#include <string_view>
#include <vector>

#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Factories/SlotDescription.h"
#include "Services/Random/IRandomSource.h"
#include "Services/Random/Xoshiro128RandomSource.h"
#include "WeightFunctions/FloatSequenceEntry.h"
#include "WeightFunctions/WeightFunctionBase.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::WeightFunctions
{
    /// <summary>Divides the possible inputs into sections and reports a different set of weight values for each.</summary>
    /// <remarks>
    ///     <para>
    ///         The first entry whose Threshold the input falls at or below is the one that answers, and an input above every
    ///         threshold gets DefaultWeights. Entries are tested in the order they were added, which AddEntry keeps ascending
    ///         by Threshold.
    ///     </para>
    ///     <para>
    ///         Configuring a vetoing entry at 50, an allowing entry at 300 and a vetoing default, for example, expresses
    ///         "only targets between 50 and 300 meters away".
    ///     </para>
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.2</seealso>
    class FloatSequenceWeightFunction final : public WeightFunctionBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& EntryBuilder();

        static const Factories::AttributeDescription& ThresholdAttribute();

        static const Factories::AttributeDescription& ThresholdMinAttribute();

        static const Factories::AttributeDescription& ThresholdMaxAttribute();

        static const Factories::AttributeDescription& RerollOnSelectAttribute();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::SlotDescription& EntrySlot();

        static const Factories::SlotDescription& DefaultSlot();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

    private:
        std::vector<std::unique_ptr<FloatSequenceEntry>> _entries;

        // Port only: the source the C# makes with new as RandomSource's initial value, owned here until the game sets
        // its own.
        Services::Random::Xoshiro128RandomSource _defaultRandomSource;

    public:
        // Internal to the library.
        /// <summary>Creates a function with no entries that reports Neutral for every input until a configuration loads.</summary>
        FloatSequenceWeightFunction();

        // Internal to the library.
        /// <summary>Creates a function with no entries that reports the given values for every input.</summary>
        explicit FloatSequenceWeightFunction(WeightValues defaultWeights);

        /// <summary>The weight values to report for an input above every entry's threshold.</summary>
        WeightValues GetDefaultWeights() const;

        // Internal to the library.
        void SetDefaultWeights(WeightValues value);

        /// <summary>
        ///     Only used by entries whose <see cref="FloatSequenceEntry.IsRandomized" /> is true, in
        ///     <see cref="FloatSequenceEntry.RollThreshold" />.
        /// </summary>
        /// <remarks>
        ///     Port: the source is the game's, which it keeps alive longer than the function, or the one Init sets from the
        ///     creation data: a source the loader made for the brain, which the brain owns, or the creation data's default,
        ///     which lives while a copy of that creation data, or the brain loaded with it, lives.
        /// </remarks>
        Services::Random::IRandomSource& GetRandomSource() const;

        // Internal to the library.
        void SetRandomSource(Services::Random::IRandomSource& value);

        /// <inheritdoc />
        bool ConvertsFloat() const override;

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

    public:
        // Internal to the library.
        /// <summary>Adds an entry. Entries must be added in ascending order of <see cref="FloatSequenceEntry.GetThreshold" />.</summary>
        /// <remarks>
        ///     <para>
        ///         An entry that rolls its threshold has to stay in order whatever it rolls, so what is compared is the new
        ///         entry's <see cref="FloatSequenceEntry.GetThresholdMin" /> against the previous entry's
        ///         <see cref="FloatSequenceEntry.GetThresholdMax" />. Two ranges that overlap would swap places on some rolls and not
        ///         others, and a configuration that does that is never what was meant.
        ///     </para>
        ///     <para>
        ///         A randomized entry takes its first roll here. Every entry reaches a function through this method, loaded or
        ///         built in code, so the roll happens once wherever the entry came from.
        ///     </para>
        ///     <para>Port: the function owns the entry from here on, and frees an entry it refuses.</para>
        /// </remarks>
        /// <exception cref="GAIA_ASSERT">
        ///     The entry's <see cref="FloatSequenceEntry.GetThresholdMin" /> is below the
        ///     <see cref="FloatSequenceEntry.GetThresholdMax" /> of the entry before it.
        /// </exception>
        void AddEntry(std::unique_ptr<FloatSequenceEntry> entry);

        /// <inheritdoc />
        WeightValues CalculateFloat(float value) override;

    protected:
        /// <summary>
        ///     Rolls a fresh threshold for every randomized entry whose <see cref="FloatSequenceEntry.GetRerollOnSelect" />
        ///     holds. Entries with a fixed threshold are the common case and are left alone.
        /// </summary>
        void OnSelect() override;

    private:
        /// <summary>Loads one entry from an Entry element, in either its fixed or its rolled threshold form.</summary>
        /// <remarks>
        ///     The order check in <see cref="AddEntry" /> and the entry constructor's check that ThresholdMax is not below
        ///     ThresholdMin are made here first, so a configuration mistake is reported as a loading error rather than asserted.
        /// </remarks>
        bool TryLoadEntry(const Specifications::SpecificationNode& entryNode,
                          const Factories::AiCreationData& creationData);

        // Backing fields of the auto-properties above.
        WeightValues _defaultWeights;
        Services::Random::IRandomSource* _randomSource = &_defaultRandomSource;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
