#pragma once

#include <memory>
#include <string_view>

#include "Considerations/WeightedConsiderationBase.h"
#include "Targets/TargetBase.h"
#include "WeightFunctions/WeightFunctionBase.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::Considerations
{
    /// <summary>Measures the distance between two targets and hands it to a weight function.</summary>
    /// <remarks>
    ///     The two ends are targets rather than positions, so either end is whichever target the configuration names, one
    ///     of the three the library ships, the character the AI controls, an entity looked up by name or a fixed point, or one
    ///     the game registered itself. Each target's <see cref="TargetBase.TryGetPosition" /> is called every cycle rather
    ///     than once at load, since a target that tracks an entity reports where the entity is at the time.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.3.2</seealso>
    class DistanceConsideration final : public WeightedConsiderationBase
    {
    private:
        // Pending loading: Builder.

        // Pending loading: IgnoreHeightAttribute.

        // Pending loading: FromSlot.

        // Pending loading: ToSlot.

        // Pending loading: MissingSlot.

    public:
        // Pending loading: Description.

        // Internal to the library.
        /// <summary>Creates a consideration that a configuration fills.</summary>
        DistanceConsideration();

        /// <summary>One end of the distance.</summary>
        Targets::TargetBase* GetFromTarget() const;

        // Internal to the library.
        /// <summary>One end of the distance.</summary>
        /// <remarks>Port: the consideration owns the target, and frees the one it held before.</remarks>
        void SetFromTarget(std::unique_ptr<Targets::TargetBase> value);

        /// <summary>The other end of the distance.</summary>
        Targets::TargetBase* GetToTarget() const;

        // Internal to the library.
        /// <summary>The other end of the distance.</summary>
        /// <remarks>Port: the consideration owns the target, and frees the one it held before.</remarks>
        void SetToTarget(std::unique_ptr<Targets::TargetBase> value);

        /// <summary>True to measure along the ground plane rather than through the air.</summary>
        bool GetIgnoreHeight() const;

        // Internal to the library.
        /// <summary>True to measure along the ground plane rather than through the air.</summary>
        void SetIgnoreHeight(bool value);

        /// <summary>What to report when FromTarget or ToTarget is null or its <see cref="TargetBase.TryGetPosition" /> fails.</summary>
        /// <remarks>
        ///     Neutral by default, so a target that has nothing to point at leaves its option alone. A configuration that
        ///     would rather veto the option until both ends exist writes Veto="true" on its Missing element, which reads as
        ///     <see cref="WeightValues.Vetoed" />.
        /// </remarks>
        WeightFunctions::WeightValues GetMissingTargetWeights() const;

        // Internal to the library.
        /// <summary>What to report when FromTarget or ToTarget is null or its <see cref="TargetBase.TryGetPosition" /> fails.</summary>
        void SetMissingTargetWeights(WeightFunctions::WeightValues value);

    protected:
        /// <inheritdoc />
        std::string_view GetQueryPhrase() const override;

        // Pending loading: OnInit.

        /// <inheritdoc />
        bool CanConvert(WeightFunctions::WeightFunctionBase& weightFunction) override;

        /// <inheritdoc />
        WeightFunctions::WeightValues CalculateWeights(WeightFunctions::WeightFunctionBase& weightFunction) override;

    private:
        // Pending loading: TryLoadTarget.

        // Backing fields of the auto-properties above.
        std::unique_ptr<Targets::TargetBase> _fromTarget;
        std::unique_ptr<Targets::TargetBase> _toTarget;
        bool _ignoreHeight = false;
        WeightFunctions::WeightValues _missingTargetWeights = WeightFunctions::WeightValues::Neutral;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
