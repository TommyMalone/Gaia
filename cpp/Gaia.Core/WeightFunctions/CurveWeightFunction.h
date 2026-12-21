#pragma once

#include <memory>
#include <string_view>

#include "Curves/Curve.h"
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
        // Pending loading: KeyframeBuilder.

        // Pending loading: InputAttribute.

        // Pending loading: ValueAttribute.

        // Pending loading: InTangentAttribute.

        // Pending loading: OutTangentAttribute.

        // Pending loading: CurveBuilder.

        // Pending loading: LinearAttribute.

        // Pending loading: KeyframeSlot.

        // Pending loading: CurveDescription.

        // Pending loading: Builder.

        // Pending loading: RankAttribute.

        // Pending loading: AddendCurveSlot.

        // Pending loading: MultiplierCurveSlot.

    public:
        // Pending loading: Description.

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

        // Pending loading: OnInit.

        /// <inheritdoc />
        WeightValues CalculateFloat(float value) override;

    private:
        // Pending loading: WarnAboutNegativeKeyframes.

        // Pending loading: TryLoadCurve.

        // Backing fields of the auto-properties above.
        std::unique_ptr<Curves::Curve> _addendCurve;
        std::unique_ptr<Curves::Curve> _multiplierCurve;
        float _rank = WeightValues::NoRank;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
