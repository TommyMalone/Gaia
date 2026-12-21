#include "Options/OptionBase.h"

#include <string>

#include "Considerations/TuningConsideration.h"
#include "Factories/AiCreationData.h"
#include "Porting/GaiaAssert.h"
#include "Porting/Invariant.h"
#include "Services/Log/LogSinkExtensions.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Options
{
    using Actions::ActionBase;
    using Considerations::ConsiderationBase;
    using Considerations::TuningConsideration;
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Specifications::SpecificationNode;
    using Strings::AiString;
    using WeightFunctions::WeightValues;

    struct OptionBase::StaticFields
    {
        AttributeDescription NameAttribute = AttributeDescription::Required(
            "Name", "Name", AttributeKind::String, "What the option is called in decisions and the log.");
    };

    const OptionBase::StaticFields& OptionBase::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const AttributeDescription& OptionBase::NameAttribute()
    {
        return GetStaticFields().NameAttribute;
    }

    OptionBase::OptionBase()
    {
        _considerations.AttachTo(*this);
    }

    OptionBase::~OptionBase() = default;

    AiString OptionBase::GetName() const
    {
        return _name;
    }

    void OptionBase::SetName(AiString value)
    {
        _name = value;
    }

    bool OptionBase::IsSelected() const
    {
        return _isSelected;
    }

    void OptionBase::SetIsSelected(bool value)
    {
        _isSelected = value;
    }

    float OptionBase::GetWeight() const
    {
        return PassesScreening() ? _considerations.GetWeight() : 0.0f;
    }

    float OptionBase::GetRank() const
    {
        return _considerations.GetRank();
    }

    bool OptionBase::IsValid() const
    {
        return GetWeight() > 0.0f;
    }

    float OptionBase::GetScreeningWeight() const
    {
        return _screeningWeight;
    }

    void OptionBase::SetScreeningWeight(float value)
    {
        _screeningWeight = value;
    }

    float OptionBase::GetScreeningRank() const
    {
        return _screeningRank;
    }

    void OptionBase::SetScreeningRank(float value)
    {
        _screeningRank = value;
    }

    bool OptionBase::PassesScreening() const
    {
        return _considerations.GetRank() >= GetScreeningRank() && _considerations.GetWeight() >= GetScreeningWeight();
    }

    float OptionBase::GetWeightBeforeScreening() const
    {
        return _considerations.GetWeight();
    }

    const std::vector<std::unique_ptr<ConsiderationBase>>& OptionBase::GetConsiderations() const
    {
        return _considerations.GetConsiderations();
    }

    const std::vector<std::unique_ptr<ActionBase>>& OptionBase::GetActions() const
    {
        return _actions;
    }

    bool OptionBase::IsDone() const
    {
        for (const std::unique_ptr<ActionBase>& action : _actions)
        {
            if (!action->IsDone())
            {
                return false;
            }
        }

        return true;
    }

    bool OptionBase::Init(AiCreationData& creationData)
    {
        // Port only: the local the C# declares inside the call as out string name.
        std::string name;

        if (!creationData.GetNode().ReadString(NameAttribute().GetName(), name))
        {
            return false;
        }

        SetName(name);

        if (!OnInit(creationData))
        {
            return false;
        }

        EnsureTuningConsideration();
        WarnWhenFixedValuesCannotSelect(creationData);
        return true;
    }

    void OptionBase::AddConsideration(std::unique_ptr<ConsiderationBase> consideration)
    {
        _considerations.Add(std::move(consideration));
    }

    void OptionBase::AddAction(std::unique_ptr<ActionBase> action)
    {
        // Port only: C# adds a null action to the list, and fails later with a NullReferenceException when IsDone,
        // Select, Deselect or Update reaches it. The C++ asserts, and refuses the null once the assert is compiled out,
        // rather than dereference it later.
        if (action == nullptr)
        {
            GAIA_ASSERT(action != nullptr, "A null action cannot be added.");
            return;
        }

        _actions.push_back(std::move(action));
    }

    void OptionBase::EnsureTuningConsideration()
    {
        if (_considerations.HasTuning())
        {
            return;
        }

        AddConsideration(std::make_unique<Considerations::TuningConsideration>());
    }

    void OptionBase::WarnWhenFixedValuesCannotSelect(const AiCreationData& creationData)
    {
        float addendSum = 0.0f;
        float multiplierProduct = 1.0f;

        for (const std::unique_ptr<ConsiderationBase>& consideration : _considerations.GetConsiderations())
        {
            // In the C#, a Stryker directive stands here, turning off a mutant of a pattern whose variable is used after
            // the if, which does not compile. Stryker does not run on the C++.
            // Port: the type pattern is not TuningConsideration tuning is AsTuningConsideration, null for any other
            // consideration, since the port has no RTTI.
            const TuningConsideration* tuning = consideration->AsTuningConsideration();

            if (tuning == nullptr)
            {
                return;
            }

            addendSum += tuning->GetWeights().GetAddend();
            multiplierProduct *= tuning->GetWeights().GetMultiplier();
        }

        if (addendSum * multiplierProduct <= 0.0f)
        {
            SpecificationNode& node = creationData.GetNode();

            Services::Log::LogWarning(creationData.GetLogSink(), creationData.GetLogChannel(),
                                      "Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " +
                                          node.GetNameSpelling() +
                                          " element's fixed values sum to a weight of 0 or less, a reasoner that "
                                          "selects by weight can never select it");
        }
    }

    void OptionBase::Calculate()
    {
        _considerations.Calculate();

        SetScreeningWeight(0.0f);
        SetScreeningRank(WeightValues::NoRank);
    }

    void OptionBase::Select()
    {
        if (IsSelected())
        {
            return;
        }

        SetIsSelected(true);
        _considerations.Select();

        for (const std::unique_ptr<ActionBase>& action : _actions)
        {
            action->Select();
        }
    }

    void OptionBase::Deselect()
    {
        if (!IsSelected())
        {
            return;
        }

        SetIsSelected(false);
        _considerations.Deselect();

        for (const std::unique_ptr<ActionBase>& action : _actions)
        {
            action->Deselect();
        }
    }

    void OptionBase::Update()
    {
        for (const std::unique_ptr<ActionBase>& action : _actions)
        {
            action->Update();
        }
    }
}
