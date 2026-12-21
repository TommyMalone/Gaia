#pragma once

#include <string_view>

#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Options/OptionBase.h"
#include "Reasoners/ReasonerBase.h"
#include "Services/Random/IRandomSource.h"
#include "Services/Random/Xoshiro128RandomSource.h"

namespace Gaia::Core::Reasoners
{
    /// <summary>
    ///     A reasoner that narrows its options to the highest rank, screens out the ones far below the best weight, and
    ///     picks among the rest at random in proportion to weight.
    /// </summary>
    /// <seealso>"Modular AI", Section 8.6.2</seealso>
    /// <seealso>Kevin Dill, "Dual-Utility Reasoning", Game AI Pro 2, CRC Press, 2015</seealso>
    class DualUtilityReasoner : public ReasonerBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::AttributeDescription& WeightScreeningFactorAttribute();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

        // Port only: the public constructor, which C# gives the class without declaring one.
        DualUtilityReasoner();

        /// <summary>Where the reasoner draws the roll that picks among the surviving options.</summary>
        Services::Random::IRandomSource& GetRandomSource() const;

        /// <summary>Where the reasoner draws the roll that picks among the surviving options.</summary>
        /// <remarks>
        ///     Port: the source is the game's, which it keeps alive longer than the reasoner, or the one Init sets from the
        ///     creation data: a source the loader made for the brain, which the brain owns, or the creation data's default,
        ///     which lives while a copy of that creation data, or the brain loaded with it, lives.
        /// </remarks>
        void SetRandomSource(Services::Random::IRandomSource& value);

        /// <summary>
        ///     How close to the best weight an option must come to remain a candidate for random-weighted selection, from 0
        ///     for no screening to 1 for only the best. The best weight within the winning rank is multiplied by this factor, and
        ///     options whose weight falls below the result are screened out before the random pick.
        /// </summary>
        /// <remarks>
        ///     Loading refuses a factor outside 0 to 1. Above 1 the threshold sits above the best weight, so every option is
        ///     screened out. Below 0 an option with a negative weight can pass screening and lower the total the roll is scaled
        ///     by, which favors the options listed first.
        /// </remarks>
        float GetWeightScreeningFactor() const;

        // Internal to the library.
        /// <summary>
        ///     How close to the best weight an option must come to remain a candidate for random-weighted selection, from 0
        ///     for no screening to 1 for only the best. The best weight within the winning rank is multiplied by this factor, and
        ///     options whose weight falls below the result are screened out before the random pick.
        /// </summary>
        void SetWeightScreeningFactor(float value);

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

        /// <inheritdoc />
        void Think() override;

    private:
        /// <summary>Chooses an option at random, in proportion to weight.</summary>
        /// <param name="totalWeightPostScreening">The sum of the options' weights, after screening.</param>
        /// <returns>The selected option, or null if no option has any weight.</returns>
        Options::OptionBase* GetWeightedRandomOption(float totalWeightPostScreening);

        // Port only: the source RandomSource starts at, which the C# makes with new. The reasoner owns it.
        Services::Random::Xoshiro128RandomSource _defaultRandomSource;

        // Backing fields of the auto-properties above.
        Services::Random::IRandomSource* _randomSource = &_defaultRandomSource;
        float _weightScreeningFactor = 0.0f;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
