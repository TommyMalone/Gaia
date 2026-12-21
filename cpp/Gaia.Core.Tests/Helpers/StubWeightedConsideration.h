#pragma once

#include <string_view>

#include <Considerations/WeightedConsiderationBase.h>
#include <WeightFunctions/WeightFunctionBase.h>
#include <WeightFunctions/WeightValues.h>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>
    ///     A weighted consideration whose query result is set by hand, standing in for one that measures something about
    ///     a world.
    /// </summary>
    /// <remarks>
    ///     It records how many times it was asked to convert, so that a spec can tell whether
    ///     <see cref="WeightedConsiderationBase" /> reached CalculateWeights at all.
    /// </remarks>
    class StubWeightedConsideration final : public Considerations::WeightedConsiderationBase
    {
    public:
        // Internal to the library.
        /// <summary>The value handed to the weight function in place of a measured one.</summary>
        float GetQueryResult() const;

        // Internal to the library.
        /// <summary>The value handed to the weight function in place of a measured one.</summary>
        void SetQueryResult(float value);

        // Internal to the library.
        /// <summary>How many times CalculateWeights has run.</summary>
        int GetCalculateWeightsCount() const;

    private:
        /// <summary>How many times CalculateWeights has run.</summary>
        void SetCalculateWeightsCount(int value);

    protected:
        /// <inheritdoc />
        std::string_view GetQueryPhrase() const override;

        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

        /// <inheritdoc />
        bool CanConvert(WeightFunctions::WeightFunctionBase& weightFunction) override;

        /// <summary>Hands QueryResult to the weight function as a float, counting the call.</summary>
        WeightFunctions::WeightValues CalculateWeights(WeightFunctions::WeightFunctionBase& weightFunction) override;

    private:
        // Backing fields of the auto-properties above.
        float _queryResult = 0.0f;
        int _calculateWeightsCount = 0;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
