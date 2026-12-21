#include "WeightFunctions/WeightFunctionBase.h"

#include <string>

#include "Porting/GaiaAssert.h"

namespace Gaia::Core::WeightFunctions
{
    WeightFunctionBase::WeightFunctionBase() = default;

    WeightFunctionBase::~WeightFunctionBase() = default;

    bool WeightFunctionBase::ConvertsBool() const
    {
        return false;
    }

    bool WeightFunctionBase::ConvertsInt() const
    {
        return ConvertsFloat();
    }

    bool WeightFunctionBase::ConvertsFloat() const
    {
        return false;
    }

    bool WeightFunctionBase::ConvertsString() const
    {
        return false;
    }

    bool WeightFunctionBase::Init(Factories::AiCreationData& creationData)
    {
        return OnInit(creationData);
    }

    bool WeightFunctionBase::OnInit([[maybe_unused]] Factories::AiCreationData& creationData)
    {
        return true;
    }

    WeightValues WeightFunctionBase::CalculateBool([[maybe_unused]] bool value)
    {
        GAIA_ASSERT(false, std::string(GetTypeName()) + " cannot convert a bool.");
        // Port only: the safe value returned once the assert is compiled out, which leaves the option alone.
        return WeightValues::Neutral;
    }

    WeightValues WeightFunctionBase::CalculateInt(int value)
    {
        return CalculateFloat(static_cast<float>(value));
    }

    WeightValues WeightFunctionBase::CalculateFloat([[maybe_unused]] float value)
    {
        GAIA_ASSERT(false, std::string(GetTypeName()) + " cannot convert a float.");
        // Port only: the safe value returned once the assert is compiled out, which leaves the option alone.
        return WeightValues::Neutral;
    }

    WeightValues WeightFunctionBase::CalculateString([[maybe_unused]] Strings::AiString value)
    {
        GAIA_ASSERT(false, std::string(GetTypeName()) + " cannot convert a string.");
        // Port only: the safe value returned once the assert is compiled out, which leaves the option alone.
        return WeightValues::Neutral;
    }

    void WeightFunctionBase::Select()
    {
        OnSelect();
    }

    void WeightFunctionBase::OnSelect()
    {
    }

    void WeightFunctionBase::Deselect()
    {
        OnDeselect();
    }

    void WeightFunctionBase::OnDeselect()
    {
    }
}
