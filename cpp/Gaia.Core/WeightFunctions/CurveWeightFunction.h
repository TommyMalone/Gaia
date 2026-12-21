#pragma once

#include <memory>
#include <string_view>

#include "Curves/Curve.h"
#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Factories/SlotDescription.h"
#include "WeightFunctions/WeightFunctionBase.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::WeightFunctions
{
    /// <summary>Runs the input through the Curve configured for the addend and the one configured for the multiplier.</summary>
    /// <remarks>
    ///     <para>
    ///         The addend and the multiplier each have a curve of their own, so the addend curve can raise the addend of an
    ///         <see cref="Options.OptionBase" /> as the input climbs while the multiplier curve vetoes that option outside a
    ///         band.
    ///     </para>
    ///     <para>
    ///         Rank is reported as configured rather than curved, because it names a tier rather than a quantity and a value
    ///         part way between two tiers means nothing.
    ///     </para>
    ///     <para>
    ///         A multiplier below 0 has no meaning, as <see cref="WeightValues.GetMultiplier" /> says, so the multiplier
    ///         curve's output is clamped at 0. A multiplier curve with any keyframe authored below 0 is reported in one
    ///         loading warning, and a segment that overshoots below 0 between keyframes clamps the same way at evaluation.
    ///     </para>
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.2</seealso>
    class CurveWeightFunction final : public WeightFunctionBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& KeyframeBuilder();

        static const Factories::AttributeDescription& InputAttribute();

        static const Factories::AttributeDescription& ValueAttribute();

        static const Factories::AttributeDescription& InTangentAttribute();

        static const Factories::AttributeDescription& OutTangentAttribute();

        static const Factories::DescriptionBuilder& CurveBuilder();

        static const Factories::AttributeDescription& LinearAttribute();

        static const Factories::SlotDescription& KeyframeSlot();

        static const Factories::ComponentDescription& CurveDescription();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::AttributeDescription& RankAttribute();

        static const Factories::SlotDescription& AddendCurveSlot();

        static const Factories::SlotDescription& MultiplierCurveSlot();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

        // Internal to the library.
        /// <summary>Creates a function that a configuration fills.</summary>
        CurveWeightFunction();

        /// <summary>The curve mapping the input to an addend, or null to contribute no addend.</summary>
        Curves::Curve* GetAddendCurve() const;

        // Internal to the library.
        /// <summary>The curve mapping the input to an addend, or null to contribute no addend.</summary>
        /// <remarks>Port: the function owns the curve, and frees the one it held before.</remarks>
        void SetAddendCurve(std::unique_ptr<Curves::Curve> value);

        /// <summary>The curve mapping the input to a multiplier, or null to leave the multiplier alone.</summary>
        Curves::Curve* GetMultiplierCurve() const;

        // Internal to the library.
        /// <summary>The curve mapping the input to a multiplier, or null to leave the multiplier alone.</summary>
        /// <remarks>Port: the function owns the curve, and frees the one it held before.</remarks>
        void SetMultiplierCurve(std::unique_ptr<Curves::Curve> value);

        /// <summary>The rank to report, whatever the input.</summary>
        float GetRank() const;

        // Internal to the library.
        /// <summary>The rank to report, whatever the input.</summary>
        void SetRank(float value);

        /// <inheritdoc />
        bool ConvertsFloat() const override;

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

    public:
        /// <inheritdoc />
        WeightValues CalculateFloat(float value) override;

    private:
        /// <summary>Warns once about a multiplier curve authored below 0, whose output will clamp at the veto.</summary>
        static void WarnAboutNegativeKeyframes(
            const Specifications::SpecificationNode& curveNode,
            const Curves::Curve& curve,
            const Factories::AiCreationData& creationData);

        /// <summary>Loads one curve from an AddendCurve or MultiplierCurve element's Keyframe children.</summary>
        /// <remarks>
        ///     A keyframe's tangents default to 0, which flattens the curve at the keyframe. A curve element carrying
        ///     Linear="true" replaces every tangent with the slope of its neighboring segment once its keyframes are loaded, so
        ///     explicit tangents and Linear do not combine. The factory refuses an empty curve element against the Keyframe slot's
        ///     minimum once Init returns, so this method does not check for one.
        /// </remarks>
        static bool TryLoadCurve(const Specifications::SpecificationNode& curveNode,
                                 const Factories::AiCreationData& creationData, std::unique_ptr<Curves::Curve>& curve);

        // Backing fields of the auto-properties above.
        std::unique_ptr<Curves::Curve> _addendCurve;
        std::unique_ptr<Curves::Curve> _multiplierCurve;
        float _rank = WeightValues::NoRank;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
