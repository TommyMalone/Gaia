#pragma once

#include <memory>
#include <vector>

#include "Considerations/ConsiderationBase.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::Options
{
    class OptionBase;
}

namespace Gaia::Core::Factories
{
    class AiCreationData;
}

namespace Gaia::Core::Considerations
{
    /// <summary>The set of considerations belonging to one option.</summary>
    /// <seealso>"Modular AI", Section 8.6.2.4, Listing 8.10</seealso>
    class ConsiderationSet final
    {
    private:
        // Port: the set owns its considerations.
        std::vector<std::unique_ptr<ConsiderationBase>> _considerations;

        /// <summary>The option the set belongs to, or null until AttachTo has been called.</summary>
        Options::OptionBase* _option = nullptr;

    public:
        // Internal to the library.
        /// <summary>Creates an empty set for its option and loading to fill.</summary>
        ConsiderationSet();

        // Port only: the deleted copy, since the set owns its considerations.
        ConsiderationSet(const ConsiderationSet&) = delete;
        ConsiderationSet& operator=(const ConsiderationSet&) = delete;

        /// <summary>The sum of the considerations' addends, as of the last Calculate.</summary>
        float GetAddend() const;

    private:
        /// <summary>The sum of the considerations' addends, as of the last Calculate.</summary>
        void SetAddend(float value);

    public:
        /// <summary>The product of the considerations' multipliers, as of the last Calculate.</summary>
        float GetMultiplier() const;

    private:
        /// <summary>The product of the considerations' multipliers, as of the last Calculate.</summary>
        void SetMultiplier(float value);

    public:
        /// <summary>The addends' sum scaled by the multipliers' product, as of the last Calculate.</summary>
        float GetWeight() const;

        /// <summary>The highest rank any consideration in the set reported.</summary>
        float GetRank() const;

    private:
        /// <summary>The highest rank any consideration in the set reported.</summary>
        void SetRank(float value);

    public:
        // Internal to the library.
        /// <summary>True if this set holds a <see cref="TuningConsideration" />, directly or inside a group at any depth.</summary>
        /// <remarks>
        ///     Set as each consideration is added. A group is filled when it is made or loaded, before any set takes it, so
        ///     Add sees everything the group holds.
        /// </remarks>
        bool HasTuning() const;

    private:
        /// <summary>True if this set holds a <see cref="TuningConsideration" />, directly or inside a group at any depth.</summary>
        void SetHasTuning(bool value);

    public:
        // Internal to the library.
        /// <summary>The considerations in the set, in the order they were added.</summary>
        /// <remarks>
        ///     Internal, and read by the component that holds the set. <see cref="OptionBase" /> reads it for the load-time
        ///     lint that judges whether an option's fixed values can ever select it, <see cref="OptionBase.Considerations" /> and
        ///     <see cref="GroupConsiderationBase.Considerations" /> hand it to readers outside the library, and a group's
        ///     CombineWeights may read it every cycle. A loop over it by index allocates nothing, and neither does a range
        ///     for over a std::vector, so a reader on the cycle path may use either.
        /// </remarks>
        const std::vector<std::unique_ptr<ConsiderationBase>>& GetConsiderations() const;

        // Internal to the library.
        /// <summary>Loads one consideration into the set for each Consideration child the node holds.</summary>
        /// <returns>True when every child loaded. False after reporting what went wrong.</returns>
        bool Init(Factories::AiCreationData& creationData);

        // Internal to the library.
        /// <summary>Evaluates every consideration and combines the results.</summary>
        void Calculate();

        // Internal to the library.
        /// <summary>Calls AttachTo on every consideration in the set with the option the set belongs to.</summary>
        void AttachTo(Options::OptionBase& option);

        // Internal to the library.
        /// <summary>Adds a consideration to the set, attaching it to the option if the set already has one.</summary>
        /// <remarks>Port: the set owns the consideration from here on.</remarks>
        void Add(std::unique_ptr<ConsiderationBase> consideration);

        // Internal to the library.
        /// <summary>Calls Select on every consideration in the set.</summary>
        void Select();

        // Internal to the library.
        /// <summary>Calls Deselect on every consideration in the set.</summary>
        void Deselect();

    private:
        // Backing fields of the auto-properties above.
        float _addend = 0.0f;
        float _multiplier = 0.0f;
        float _rank = WeightFunctions::WeightValues::NoRank;
        bool _hasTuning = false;
    };
}
