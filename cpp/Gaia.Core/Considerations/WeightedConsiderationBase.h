#pragma once

#include <memory>
#include <string_view>

#include "Considerations/ConsiderationBase.h"
#include "Factories/SlotDescription.h"
#include "WeightFunctions/WeightFunctionBase.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::Specifications
{
    class SpecificationNode;
}

namespace Gaia::Core::Considerations
{
    /// <summary>
    ///     A consideration that queries one thing about the situation and hands the answer to a weight function, which
    ///     turns it into weight values.
    /// </summary>
    /// <remarks>
    ///     Splitting the two apart is what lets a single <see cref="DistanceConsideration" /> serve any number of
    ///     options. The class knows how to measure a distance, and the configured weight function decides what a given
    ///     distance means. The same distance can raise the addend on one option and report <see cref="WeightValues.Vetoed" />
    ///     for another.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.2</seealso>
    class WeightedConsiderationBase : public ConsiderationBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

    public:
        /// <summary>
        ///     Describes the one WeightFunction child a weighted consideration needs and reads by, for a derived
        ///     consideration's description to add.
        /// </summary>
        /// <remarks>
        ///     Public so that a weighted consideration a game writes adds the piece its base reads rather than restating the
        ///     element name in a description of its own. The slot's minimum of one is the factory's to hold once the
        ///     consideration's Init returns.
        /// </remarks>
        static const Factories::SlotDescription& WeightFunctionSlot();

        /// <summary>
        ///     The weight function this consideration hands its query result to. A consideration with none reports neutral
        ///     values.
        /// </summary>
        /// <remarks>
        ///     Settable by a derived type as well as by loading, so a game's own consideration built outside the library can
        ///     hold a weight function of the game's own.
        /// </remarks>
        WeightFunctions::WeightFunctionBase* GetWeightFunction() const;

        // Internal to the library, and protected to a game's derived class.
        /// <summary>
        ///     The weight function this consideration hands its query result to. A consideration with none reports neutral
        ///     values.
        /// </summary>
        /// <remarks>Port: the consideration owns its weight function, and frees the one it held before.</remarks>
        void SetWeightFunction(std::unique_ptr<WeightFunctions::WeightFunctionBase> value);

    protected:
        /// <summary>The kind of value this consideration hands its weight function, such as "a float".</summary>
        /// <remarks>
        ///     A noun phrase carrying its own article, since two messages splice it in whole. The load error in
        ///     TryLoadWeightFunction says the function "does not convert a float", and the warning a variable consideration logs
        ///     when its variable is missing says it "has never been written as a float".
        /// </remarks>
        virtual std::string_view GetQueryPhrase() const = 0;

    public:
        // Internal to the library, and protected to a game's derived class.
        /// <summary>Builds a WeightFunction child element into <see cref="GetWeightFunction" />.</summary>
        /// <remarks>
        ///     The function's kind is checked here, at load, because a function that cannot convert what the consideration
        ///     measures would otherwise load clean and assert on the decision path the first time the option is evaluated.
        /// </remarks>
        bool TryLoadWeightFunction(Specifications::SpecificationNode& child, Factories::AiCreationData& creationData);

    protected:

        /// <summary>True when the given function converts the kind of value this consideration hands it.</summary>
        virtual bool CanConvert(WeightFunctions::WeightFunctionBase& weightFunction) = 0;

    public:
        /// <inheritdoc />
        void Calculate() override;

    protected:
        /// <summary>
        ///     Queries the situation and converts the answer using the given weight function, by calling whichever of
        ///     <see cref="WeightFunctionBase.CalculateBool" />, <see cref="WeightFunctionBase.CalculateInt" />,
        ///     <see cref="WeightFunctionBase.CalculateFloat" /> or <see cref="WeightFunctionBase.CalculateString" /> matches the
        ///     type of the query.
        /// </summary>
        /// <param name="weightFunction">The configured weight function, never null.</param>
        /// <returns>The weight values this consideration reports this cycle.</returns>
        virtual WeightFunctions::WeightValues CalculateWeights(WeightFunctions::WeightFunctionBase& weightFunction) = 0;

        /// <inheritdoc />
        void OnSelect() override;

        /// <inheritdoc />
        void OnDeselect() override;

    private:
        // Backing field of the auto-property above.
        std::unique_ptr<WeightFunctions::WeightFunctionBase> _weightFunction;
    };
}
