#pragma once

#include "Factories/IAiComponent.h"
#include "Strings/AiString.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::WeightFunctions
{
    /// <summary>
    ///     A conversion from a value a consideration measured to the weight values it reports, which a
    ///     <see cref="Considerations.WeightedConsiderationBase" /> does with what it reads and an
    ///     <see cref="Considerations.ExecutionHistoryConsideration" /> does with elapsed time.
    /// </summary>
    /// <remarks>
    ///     The weight functions this library ships have internal constructors, so game code makes one by loading it
    ///     through <see cref="Factories.GaiaLoader" />.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.2, Listing 8.2</seealso>
    class WeightFunctionBase : public Factories::IAiComponent
    {
    protected:
        // Port only: the protected constructor, which keeps the class abstract as C# declares it.
        WeightFunctionBase();

    public:
        // Port only: the virtual destructor, since a consideration owns its weight function through this base.
        virtual ~WeightFunctionBase();

        // Port only: the deleted copy, since a weight function is shared by reference in C#.
        WeightFunctionBase(const WeightFunctionBase&) = delete;
        WeightFunctionBase& operator=(const WeightFunctionBase&) = delete;

        /// <summary>True when CalculateBool converts rather than asserts.</summary>
        /// <remarks>
        ///     The conversion flags are how loading refuses a function wired to a consideration it cannot serve, turning a
        ///     decision-path assert into a load error naming the file and line. A derived function overrides the flags for
        ///     exactly the conversions it overrides, and a game's own considerations may consult them the same way.
        /// </remarks>
        virtual bool ConvertsBool() const;

        /// <summary>True when CalculateInt converts, following ConvertsFloat the way CalculateInt forwards.</summary>
        virtual bool ConvertsInt() const;

        /// <summary>True when CalculateFloat converts rather than asserts.</summary>
        virtual bool ConvertsFloat() const;

        /// <summary>True when CalculateString converts rather than asserts.</summary>
        virtual bool ConvertsString() const;

        /// <summary>Loads this function's configuration from the creation data's node.</summary>
        /// <returns>True when the configuration loaded. False after reporting what went wrong.</returns>
        // Port: final, since the C# implements the interface with a member no derived function overrides.
        bool Init(Factories::AiCreationData& creationData) final;

    protected:
        /// <summary>Loads the derived function's own configuration.</summary>
        /// <remarks>
        ///     The factory has already refused whatever the description does not name, and the default returns true, so a
        ///     weight function with nothing of its own to load leaves this alone.
        /// </remarks>
        /// <returns>True when the configuration loaded. False after reporting what went wrong.</returns>
        virtual bool OnInit(Factories::AiCreationData& creationData);

    public:
        /// <summary>Converts a bool.</summary>
        /// <exception cref="GAIA_ASSERT">This function does not convert a bool.</exception>
        virtual WeightValues CalculateBool(bool value);

        /// <summary>Converts an int, which forwards to CalculateFloat unless overridden.</summary>
        virtual WeightValues CalculateInt(int value);

        /// <summary>Converts a float.</summary>
        /// <exception cref="GAIA_ASSERT">This function does not convert a float.</exception>
        virtual WeightValues CalculateFloat(float value);

        /// <summary>Converts a string.</summary>
        /// <exception cref="GAIA_ASSERT">This function does not convert a string.</exception>
        virtual WeightValues CalculateString(Strings::AiString value);

        /// <summary>
        ///     Called by the consideration holding this function when the option that consideration scores is selected.
        ///     OnSelect runs.
        /// </summary>
        void Select();

    protected:
        /// <summary>Called by Select, so a derived function can act on the moment.</summary>
        virtual void OnSelect();

    public:
        /// <summary>Called when the associated option is deselected. OnDeselect runs.</summary>
        void Deselect();

    protected:
        /// <summary>Called by Deselect, so a derived function can act on the moment.</summary>
        virtual void OnDeselect();
    };
}
