#include "Considerations/ConsiderationSet.h"

#include "Considerations/GroupConsiderationBase.h"
#include "Considerations/TuningConsideration.h"
#include "Factories/AiCreationData.h"
#include "Factories/FactorySet.h"
#include "Porting/GaiaAssert.h"
#include "Porting/Numbers.h"
#include "Specifications/SpecificationNode.h"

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

    bool ConsiderationSet::Init(Factories::AiCreationData& creationData)
    {
        Specifications::SpecificationNode& node = creationData.GetNode();

        // Every child is a Consideration, since the factory refused anything else against the description.
        for (const std::shared_ptr<Specifications::SpecificationNode>& child : node.GetChildren())
        {
            // Port: the child's creation data is a named local, since TryCreate takes it by reference, and so is the
            // consideration the C# declares inside the call as out ConsiderationBase? consideration.
            Factories::AiCreationData childData = creationData.ForChild(*child);
            std::unique_ptr<ConsiderationBase> consideration;

            if (!creationData.GetFactories().GetConsiderations().TryCreate(childData, consideration))
            {
                return false;
            }

            Add(std::move(consideration));
        }

        return true;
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
        // Port only: C# adds a null consideration to the list, then fails with a NullReferenceException at AttachTo
        // when the set has an option, or later in Calculate, Select, Deselect or AttachTo when it has none, as in a
        // group built in code. The C++ asserts, and refuses the null once the assert is compiled out, rather than
        // dereference it.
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
