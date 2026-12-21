#include "Considerations/DistanceConsideration.h"

#include "Factories/AiCreationData.h"
#include "Factories/AttributeKind.h"
#include "Factories/ConceptualAbstraction.h"
#include "Factories/FactorySet.h"
#include "Porting/Invariant.h"
#include "Spatial/Vector3.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Considerations
{
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Factories::SlotDescription;
    using Spatial::Vector3;
    using Specifications::SpecificationNode;
    using Targets::TargetBase;
    using WeightFunctions::WeightFunctionBase;
    using WeightFunctions::WeightValues;

    struct DistanceConsideration::StaticFields
    {
        DescriptionBuilder Builder =
            DescriptionBuilder(ConceptualAbstraction::Considerations, "Measures the distance between two targets.");

        AttributeDescription IgnoreHeightAttribute = Builder.Optional(
            "IgnoreHeight", AttributeKind::Bool, "false", "True to measure along the ground rather than through the air.");

        SlotDescription FromSlot = Builder.Slot("From", ConceptualAbstraction::Targets, 1, 1);

        SlotDescription ToSlot = Builder.Slot("To", ConceptualAbstraction::Targets, 1, 1);

        SlotDescription MissingSlot = Builder.Add(WeightFunctionSlot()).Slot("Missing", WeightValues::Description(), 0, 1);

        ComponentDescription Description = Builder.Build();
    };

    const DistanceConsideration::StaticFields& DistanceConsideration::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& DistanceConsideration::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& DistanceConsideration::IgnoreHeightAttribute()
    {
        return GetStaticFields().IgnoreHeightAttribute;
    }

    const SlotDescription& DistanceConsideration::FromSlot()
    {
        return GetStaticFields().FromSlot;
    }

    const SlotDescription& DistanceConsideration::ToSlot()
    {
        return GetStaticFields().ToSlot;
    }

    const SlotDescription& DistanceConsideration::MissingSlot()
    {
        return GetStaticFields().MissingSlot;
    }

    const ComponentDescription& DistanceConsideration::Description()
    {
        return GetStaticFields().Description;
    }

    DistanceConsideration::DistanceConsideration() = default;

    TargetBase* DistanceConsideration::GetFromTarget() const
    {
        return _fromTarget.get();
    }

    void DistanceConsideration::SetFromTarget(std::unique_ptr<TargetBase> value)
    {
        _fromTarget = std::move(value);
    }

    TargetBase* DistanceConsideration::GetToTarget() const
    {
        return _toTarget.get();
    }

    void DistanceConsideration::SetToTarget(std::unique_ptr<TargetBase> value)
    {
        _toTarget = std::move(value);
    }

    bool DistanceConsideration::GetIgnoreHeight() const
    {
        return _ignoreHeight;
    }

    void DistanceConsideration::SetIgnoreHeight(bool value)
    {
        _ignoreHeight = value;
    }

    WeightValues DistanceConsideration::GetMissingTargetWeights() const
    {
        return _missingTargetWeights;
    }

    void DistanceConsideration::SetMissingTargetWeights(WeightValues value)
    {
        _missingTargetWeights = value;
    }

    std::string_view DistanceConsideration::GetQueryPhrase() const
    {
        return "a float";
    }

    bool DistanceConsideration::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        if (node.HasAttribute(IgnoreHeightAttribute().GetName()))
        {
            // Port only: the local the C# declares inside the call as out bool ignoreHeight.
            bool ignoreHeight = false;

            if (!node.ReadBool(IgnoreHeightAttribute().GetName(), ignoreHeight))
            {
                return false;
            }

            SetIgnoreHeight(ignoreHeight);
        }

        // Every child is one of the four slots, since the factory refused anything else against the description.
        for (const std::shared_ptr<SpecificationNode>& child : node.GetChildren())
        {
            if (child->GetName() == FromSlot().GetName())
            {
                // Port only: the local the C# declares inside the call as out TargetBase? fromTarget.
                std::unique_ptr<TargetBase> fromTarget;

                if (!TryLoadTarget(*child, creationData, fromTarget))
                {
                    return false;
                }

                SetFromTarget(std::move(fromTarget));
            }
            else if (child->GetName() == ToSlot().GetName())
            {
                // Port only: the local the C# declares inside the call as out TargetBase? toTarget.
                std::unique_ptr<TargetBase> toTarget;

                if (!TryLoadTarget(*child, creationData, toTarget))
                {
                    return false;
                }

                SetToTarget(std::move(toTarget));
            }
            else if (child->GetName() == MissingSlot().GetName())
            {
                // Port only: the local the C# declares inside the call as out WeightValues missingWeights.
                WeightValues missingWeights;

                if (!WeightValues::TryRead(*child, missingWeights))
                {
                    return false;
                }

                SetMissingTargetWeights(missingWeights);
            }
            else if (child->GetName() == WeightFunctionSlot().GetName())
            {
                if (!TryLoadWeightFunction(*child, creationData))
                {
                    return false;
                }
            }
        }

        // The two ends are refused together in one sentence, which the factory's count of each slot alone cannot
        // say. The WeightFunction slot's minimum is the factory's to hold once this returns.
        if (GetFromTarget() == nullptr || GetToTarget() == nullptr)
        {
            creationData.ReportError("Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " +
                                     node.GetNameSpelling() + " element needs both a From and a To element");
            return false;
        }

        return true;
    }

    bool DistanceConsideration::CanConvert(WeightFunctionBase& weightFunction)
    {
        return weightFunction.ConvertsFloat();
    }

    WeightValues DistanceConsideration::CalculateWeights(WeightFunctionBase& weightFunction)
    {
        if (GetFromTarget() == nullptr || GetToTarget() == nullptr)
        {
            return GetMissingTargetWeights();
        }

        // Port only: the locals the C# declares inside the calls as out Vector3 from and out Vector3 to.
        Vector3 from;
        Vector3 to;

        if (!GetFromTarget()->TryGetPosition(from) || !GetToTarget()->TryGetPosition(to))
        {
            return GetMissingTargetWeights();
        }

        if (GetIgnoreHeight())
        {
            from = Vector3(from.GetX(), 0.0f, from.GetZ());
            to = Vector3(to.GetX(), 0.0f, to.GetZ());
        }

        return weightFunction.CalculateFloat(Vector3::Distance(from, to));
    }

    bool DistanceConsideration::TryLoadTarget(
        SpecificationNode& roleNode,
        AiCreationData& creationData,
        std::unique_ptr<TargetBase>& target)
    {
        // Port: the child's creation data is a named local, since TryCreate takes it by reference.
        AiCreationData childData = creationData.ForChild(roleNode);
        return creationData.GetFactories().GetTargets().TryCreate(childData, target);
    }

    std::string_view DistanceConsideration::GetTypeName() const
    {
        return "DistanceConsideration";
    }
}
