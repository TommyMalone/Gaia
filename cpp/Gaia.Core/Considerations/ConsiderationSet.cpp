#include "Considerations/ConsiderationSet.h"

#include "Considerations/GroupConsiderationBase.h"
#include "Considerations/TuningConsideration.h"
#include "Porting/GaiaAssert.h"
#include "Porting/Numbers.h"

namespace Gaia::Core::Considerations
{
    using WeightFunctions::WeightValues;

    ConsiderationSet::ConsiderationSet() = default;

    float ConsiderationSet::GetAddend() const
    {
        return _addend;
    }

    void ConsiderationSet::SetAddend(float value)
    {
        _addend = value;
    }

    float ConsiderationSet::GetMultiplier() const
    {
        return _multiplier;
    }

    void ConsiderationSet::SetMultiplier(float value)
    {
        _multiplier = value;
    }

    float ConsiderationSet::GetWeight() const
    {
        return GetAddend() * GetMultiplier();
    }

    float ConsiderationSet::GetRank() const
    {
        return _rank;
    }

    void ConsiderationSet::SetRank(float value)
    {
        _rank = value;
    }

    bool ConsiderationSet::HasTuning() const
    {
        return _hasTuning;
    }

    void ConsiderationSet::SetHasTuning(bool value)
    {
        _hasTuning = value;
    }

    const std::vector<std::unique_ptr<ConsiderationBase>>& ConsiderationSet::GetConsiderations() const
    {
        return _considerations;
    }

    void ConsiderationSet::Calculate()
    {
        float addend = 0.0f;
        float multiplier = 1.0f;
        float rank = WeightValues::NoRank;

        for (const std::unique_ptr<ConsiderationBase>& consideration : _considerations)
        {
            consideration->Calculate();

            WeightValues weights = consideration->GetWeights();
            addend += weights.GetAddend();
            multiplier *= weights.GetMultiplier();
            rank = Porting::Max(rank, weights.GetRank());
        }

        SetAddend(addend);
        SetMultiplier(multiplier);
        SetRank(rank);
    }

    void ConsiderationSet::AttachTo(Options::OptionBase& option)
    {
        _option = &option;

        for (const std::unique_ptr<ConsiderationBase>& consideration : _considerations)
        {
            consideration->AttachTo(option);
        }
    }

    void ConsiderationSet::Add(std::unique_ptr<ConsiderationBase> consideration)
    {
        // Port only: C# fails on a null consideration with a NullReferenceException. The C++ asserts, and refuses the
        // null once the assert is compiled out, rather than dereference it.
        if (consideration == nullptr)
        {
            GAIA_ASSERT(consideration != nullptr, "A null consideration cannot be added.");
            return;
        }

        _considerations.push_back(std::move(consideration));
        ConsiderationBase& added = *_considerations.back();

        if (_option != nullptr)
        {
            added.AttachTo(*_option);
        }

        // Port: C# tests the type with the pattern consideration is TuningConsideration or GroupConsiderationBase
        // { HasTuning: true }. The port has no RTTI, and AsTuningConsideration and AsGroupConsiderationBase answer the
        // type test.
        if (added.AsTuningConsideration() != nullptr ||
            (added.AsGroupConsiderationBase() != nullptr && added.AsGroupConsiderationBase()->HasTuning()))
        {
            // Set once and never cleared, since nothing removes a consideration from the set.
            SetHasTuning(true);
        }
    }

    void ConsiderationSet::Select()
    {
        for (const std::unique_ptr<ConsiderationBase>& consideration : _considerations)
        {
            consideration->Select();
        }
    }

    void ConsiderationSet::Deselect()
    {
        for (const std::unique_ptr<ConsiderationBase>& consideration : _considerations)
        {
            consideration->Deselect();
        }
    }
}
