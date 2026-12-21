#include "Reasoners/DualUtilityReasoner.h"

#include <string>

#include "Factories/AiCreationData.h"
#include "Factories/AttributeKind.h"
#include "Factories/ConceptualAbstraction.h"
#include "Specifications/SpecificationNode.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::Reasoners
{
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Options::OptionBase;
    using Services::Random::IRandomSource;
    using Specifications::SpecificationNode;
    using WeightFunctions::WeightValues;

    struct DualUtilityReasoner::StaticFields
    {
        DescriptionBuilder Builder = DescriptionBuilder(
            ConceptualAbstraction::Reasoners,
            "Picks among the options of the highest rank at random, in proportion to their weights.");

        AttributeDescription WeightScreeningFactorAttribute = Builder.Optional(
            "WeightScreeningFactor", AttributeKind::Float, "0",
            "How close to the best weight an option must come to stay in the pick, from 0 for no screening to 1 for the "
            "best alone.");

        ComponentDescription Description = Builder.Add(OptionSlot()).Build();
    };

    const DualUtilityReasoner::StaticFields& DualUtilityReasoner::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& DualUtilityReasoner::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& DualUtilityReasoner::WeightScreeningFactorAttribute()
    {
        return GetStaticFields().WeightScreeningFactorAttribute;
    }

    const ComponentDescription& DualUtilityReasoner::Description()
    {
        return GetStaticFields().Description;
    }

    DualUtilityReasoner::DualUtilityReasoner() = default;

    IRandomSource& DualUtilityReasoner::GetRandomSource() const
    {
        return *_randomSource;
    }

    void DualUtilityReasoner::SetRandomSource(IRandomSource& value)
    {
        _randomSource = &value;
    }

    float DualUtilityReasoner::GetWeightScreeningFactor() const
    {
        return _weightScreeningFactor;
    }

    void DualUtilityReasoner::SetWeightScreeningFactor(float value)
    {
        _weightScreeningFactor = value;
    }

    bool DualUtilityReasoner::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        SetRandomSource(creationData.GetRandomSource());

        if (node.HasAttribute(WeightScreeningFactorAttribute().GetName()))
        {
            // Port only: the local the C# declares inside the call as out float weightScreeningFactor.
            float weightScreeningFactor = 0.0f;

            if (!node.ReadFloat(WeightScreeningFactorAttribute().GetName(), weightScreeningFactor))
            {
                return false;
            }

            if (weightScreeningFactor < 0.0f || weightScreeningFactor > 1.0f)
            {
                // Port only: the local the C# declares inside the call as out string factorText.
                std::string factorText;
                node.TryGetString(WeightScreeningFactorAttribute().GetName(), factorText);
                node.ReportMalformed(WeightScreeningFactorAttribute().GetName(), factorText, "between 0 and 1");
                return false;
            }

            SetWeightScreeningFactor(weightScreeningFactor);
        }

        return true;
    }

    void DualUtilityReasoner::Think()
    {
        // 1. Eliminate the options with a weight of zero.
        // 2. Find the highest rank category, and eliminate options that don't belong to it. The search starts at no
        //    rank, so when no valid option reports a rank, every option is in the top category.
        float highestRank = WeightValues::NoRank;
        for (const std::unique_ptr<OptionBase>& option : GetMutableOptions())
        {
            if (option->IsValid() && option->GetRank() > highestRank)
            {
                highestRank = option->GetRank();
            }
        }

        float highestWeightInTopRank = 0.0f;
        for (const std::unique_ptr<OptionBase>& option : GetMutableOptions())
        {
            // Any option with a Rank below ScreeningRank returns a Weight of 0 from here on, so the highest
            // weight found in this pass is the highest weight in the top rank category.
            option->SetScreeningRank(highestRank);

            if (option->GetWeight() > highestWeightInTopRank)
            {
                highestWeightInTopRank = option->GetWeight();
            }
        }

        // 3. Eliminate options much worse than the best remaining one. A factor of 0 skips this step.
        float screeningWeight = highestWeightInTopRank * GetWeightScreeningFactor();
        float totalWeightPostScreening = 0.0f;

        for (const std::unique_ptr<OptionBase>& option : GetMutableOptions())
        {
            option->SetScreeningWeight(screeningWeight);
            // option.Weight returns 0 if the option's Weight is below its ScreeningWeight.
            totalWeightPostScreening += option->GetWeight();
        }

        // 4. Use weight-based random to select from the options that remain.
        SelectOption(GetWeightedRandomOption(totalWeightPostScreening));
    }

    OptionBase* DualUtilityReasoner::GetWeightedRandomOption(float totalWeightPostScreening)
    {
        if (totalWeightPostScreening <= 0.0f)
        {
            return nullptr;
        }

        float normalizedRoll = GetRandomSource().NextFloat();
        SetLastDecisionRoll(normalizedRoll);

        float roll = normalizedRoll * totalWeightPostScreening;
        OptionBase* selected = nullptr;

        for (const std::unique_ptr<OptionBase>& option : GetMutableOptions())
        {
            if (option->GetWeight() <= 0.0f)
            {
                continue;
            }

            selected = option.get();
            roll -= option->GetWeight();

            if (roll < 0.0f)
            {
                break;
            }
        }

        return selected;
    }

    std::string_view DualUtilityReasoner::GetTypeName() const
    {
        return "DualUtilityReasoner";
    }
}
