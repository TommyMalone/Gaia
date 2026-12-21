#pragma once

#include <Strings/AiString.h>
#include <WeightFunctions/WeightFunctionBase.h>
#include <WeightFunctions/WeightValues.h>
#include <string_view>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>
    ///     A weight function that remembers what it was passed and counts the calls it receives, reporting the configured
    ///     Result, for specs that care about what reached the weight function rather than what it computed.
    /// </summary>
    class RecordingWeightFunction final : public WeightFunctions::WeightFunctionBase
    {
    public:
        // Internal to the library.
        /// <summary>The values every conversion reports.</summary>
        WeightFunctions::WeightValues GetResult() const;

        // Internal to the library.
        /// <summary>The values every conversion reports.</summary>
        void SetResult(WeightFunctions::WeightValues value);

        // Internal to the library.
        /// <summary>The value passed to the most recent CalculateFloat.</summary>
        float GetLastFloat() const;

        // Internal to the library.
        /// <summary>The value passed to the most recent CalculateBool.</summary>
        bool GetLastBool() const;

        // Internal to the library.
        /// <summary>The value passed to the most recent CalculateInt.</summary>
        int GetLastInt() const;

        // Internal to the library.
        /// <summary>The value passed to the most recent CalculateString.</summary>
        Strings::AiString GetLastString() const;

        // Internal to the library.
        /// <summary>How many times a conversion of any kind has been asked for.</summary>
        int GetCalculationCount() const;

        // Internal to the library.
        /// <summary>How many times Select has been called.</summary>
        int GetSelectCount() const;

        // Internal to the library.
        /// <summary>How many times Deselect has been called.</summary>
        int GetDeselectCount() const;

    private:
        // Port only: the private setters of the auto-properties above, which C# writes as private set.
        void SetLastFloat(float value);
        void SetLastBool(bool value);
        void SetLastInt(int value);
        void SetLastString(Strings::AiString value);
        void SetCalculationCount(int value);
        void SetSelectCount(int value);
        void SetDeselectCount(int value);

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

    public:
        /// <summary>Remembers the value as LastBool, counts the call and reports Result.</summary>
        WeightFunctions::WeightValues CalculateBool(bool value) override;

        /// <summary>Remembers the value as LastInt, counts the call and reports Result.</summary>
        /// <remarks>
        ///     Overridden because the base's CalculateInt forwards to CalculateFloat, which would record the value as
        ///     LastFloat and leave a spec unable to tell an int apart from a float.
        /// </remarks>
        WeightFunctions::WeightValues CalculateInt(int value) override;

        /// <summary>Remembers the value as LastFloat, counts the call and reports Result.</summary>
        WeightFunctions::WeightValues CalculateFloat(float value) override;

        /// <summary>Remembers the value as LastString, counts the call and reports Result.</summary>
        WeightFunctions::WeightValues CalculateString(Strings::AiString value) override;

    protected:
        /// <summary>Counts the call in SelectCount.</summary>
        void OnSelect() override;

        /// <summary>Counts the call in DeselectCount.</summary>
        void OnDeselect() override;

    private:
        // Backing fields of the auto-properties above.
        WeightFunctions::WeightValues _result = WeightFunctions::WeightValues::Neutral;
        float _lastFloat = 0.0f;
        bool _lastBool = false;
        int _lastInt = 0;
        Strings::AiString _lastString;
        int _calculationCount = 0;
        int _selectCount = 0;
        int _deselectCount = 0;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
