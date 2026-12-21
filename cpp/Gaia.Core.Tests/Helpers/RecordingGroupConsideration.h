#pragma once

#include <memory>
#include <optional>
#include <string_view>
#include <vector>

#include <Considerations/ConsiderationBase.h>
#include <Considerations/GroupConsiderationBase.h>
#include <WeightFunctions/WeightValues.h>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>A group whose answer is set by hand and which records what it saw when the base asked it.</summary>
    class RecordingGroupConsideration final : public Considerations::GroupConsiderationBase
    {
    public:
        // Internal to the library.
        /// <summary>Creates a group that holds nothing until a configuration loads.</summary>
        RecordingGroupConsideration();

        // Internal to the library.
        /// <summary>Creates a group that holds the given considerations.</summary>
        /// <remarks>Port: the group owns the considerations from here on.</remarks>
        explicit RecordingGroupConsideration(
            std::vector<std::unique_ptr<Considerations::ConsiderationBase>> considerations);

        // Internal to the library.
        /// <summary>What CombineWeights reports, or null to report Totals.</summary>
        std::optional<WeightFunctions::WeightValues> GetAnswer() const;

        // Internal to the library.
        /// <summary>What CombineWeights reports, or null to report Totals.</summary>
        void SetAnswer(std::optional<WeightFunctions::WeightValues> value);

        // Internal to the library.
        /// <summary>What OnGroupInit reports, true unless a spec sets it.</summary>
        bool GetGroupInitAnswer() const;

        // Internal to the library.
        /// <summary>What OnGroupInit reports, true unless a spec sets it.</summary>
        void SetGroupInitAnswer(bool value);

        // Internal to the library.
        /// <summary>How many considerations the group held when OnGroupInit ran, or -1 until it runs.</summary>
        int GetCountAtGroupInit() const;

        // Internal to the library.
        /// <summary>The first held consideration's addend when CombineWeights last ran.</summary>
        float GetFirstAddendAtCombine() const;

        // Internal to the library.
        /// <summary>Totals as CombineWeights last read it.</summary>
        WeightFunctions::WeightValues GetTotalsAtCombine() const;

        // Internal to the library.
        /// <summary>The sum of every held addend CombineWeights has read by index, across every time it was asked.</summary>
        float GetAddendSum() const;

    private:
        // Port only: the private setters of the auto-properties above, which C# writes as private set.
        void SetCountAtGroupInit(int value);
        void SetFirstAddendAtCombine(float value);
        void SetTotalsAtCombine(WeightFunctions::WeightValues value);
        void SetAddendSum(float value);

    protected:
        /// <summary>Records how many considerations are held, then reports GroupInitAnswer.</summary>
        bool OnGroupInit(Factories::AiCreationData& creationData) override;

        /// <summary>Records what it reads, then reports Answer, or Totals when Answer is null.</summary>
        WeightFunctions::WeightValues CombineWeights() override;

    private:
        // Backing fields of the auto-properties above.
        std::optional<WeightFunctions::WeightValues> _answer;
        bool _groupInitAnswer = true;
        int _countAtGroupInit = -1;
        float _firstAddendAtCombine = 0.0f;
        WeightFunctions::WeightValues _totalsAtCombine;
        float _addendSum = 0.0f;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
