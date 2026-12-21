#include "WeightFunctions/CurveWeightFunction.h"

#include <cstddef>
#include <unordered_map>
#include <utility>

#include "Curves/CurveKeyframe.h"
#include "Factories/AiCreationData.h"
#include "Factories/AttributeKind.h"
#include "Factories/ConceptualAbstraction.h"
#include "Porting/Dictionary.h"
#include "Porting/Invariant.h"
#include "Porting/Numbers.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::WeightFunctions
{
    using Curves::Curve;
    using Curves::CurveKeyframe;
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Factories::SlotDescription;
    using Specifications::SpecificationNode;

    namespace
    {
        // Port only: InputHash and InputEquals, what a Dictionary<float, int> compares its keys by, float.GetHashCode
        // and float.Equals, so linesByInput finds an input as the C# dictionary does.
        struct InputHash
        {
            std::size_t operator()(float input) const
            {
                return static_cast<std::size_t>(static_cast<unsigned int>(Porting::GetHashCode(input)));
            }
        };

        struct InputEquals
        {
            bool operator()(float left, float right) const
            {
                return Porting::Equals(left, right);
            }
        };
    }

    struct CurveWeightFunction::StaticFields
    {
        DescriptionBuilder KeyframeBuilder =
            DescriptionBuilder("One point on the curve, with the slope into it and out of it.");

        AttributeDescription InputAttribute =
            KeyframeBuilder.Required("Input", AttributeKind::Float, "The input this point is at.");

        AttributeDescription ValueAttribute =
            KeyframeBuilder.Required("Value", AttributeKind::Float, "The output at this input.");

        AttributeDescription InTangentAttribute =
            KeyframeBuilder.Optional("InTangent", AttributeKind::Float, "0", "The slope arriving at the point.");

        AttributeDescription OutTangentAttribute =
            KeyframeBuilder.Optional("OutTangent", AttributeKind::Float, "0", "The slope leaving the point.");

        DescriptionBuilder CurveBuilder = DescriptionBuilder("A curve through its keyframes.");

        AttributeDescription LinearAttribute = CurveBuilder.Optional(
            "Linear", AttributeKind::Bool, "false",
            "True to join the keyframes with straight lines in place of their slopes.");

        // Port only: KeyframeDescription, the description KeyframeBuilder.Build() makes for KeyframeSlot, held here
        // because the slot points at it.
        ComponentDescription KeyframeDescription = KeyframeBuilder.Build();

        SlotDescription KeyframeSlot =
            CurveBuilder.Slot("Keyframe", KeyframeDescription, 1, SlotDescription::Unbounded);

        ComponentDescription CurveDescription = CurveBuilder.Build();

        DescriptionBuilder Builder = DescriptionBuilder(
            ConceptualAbstraction::WeightFunctions,
            "Maps the input through one curve for the addend and another for the multiplier.");

        AttributeDescription RankAttribute = Builder.Optional(
            "Rank", AttributeKind::Float, std::nullopt,
            "The tier the option is put in, whatever the input. Absent, the lowest tier.");

        SlotDescription AddendCurveSlot = Builder.Slot("AddendCurve", CurveDescription, 0, 1);

        SlotDescription MultiplierCurveSlot = Builder.Slot("MultiplierCurve", CurveDescription, 0, 1);

        ComponentDescription Description = Builder.Build();
    };

    const CurveWeightFunction::StaticFields& CurveWeightFunction::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& CurveWeightFunction::KeyframeBuilder()
    {
        return GetStaticFields().KeyframeBuilder;
    }

    const AttributeDescription& CurveWeightFunction::InputAttribute()
    {
        return GetStaticFields().InputAttribute;
    }

    const AttributeDescription& CurveWeightFunction::ValueAttribute()
    {
        return GetStaticFields().ValueAttribute;
    }

    const AttributeDescription& CurveWeightFunction::InTangentAttribute()
    {
        return GetStaticFields().InTangentAttribute;
    }

    const AttributeDescription& CurveWeightFunction::OutTangentAttribute()
    {
        return GetStaticFields().OutTangentAttribute;
    }

    const DescriptionBuilder& CurveWeightFunction::CurveBuilder()
    {
        return GetStaticFields().CurveBuilder;
    }

    const AttributeDescription& CurveWeightFunction::LinearAttribute()
    {
        return GetStaticFields().LinearAttribute;
    }

    const SlotDescription& CurveWeightFunction::KeyframeSlot()
    {
        return GetStaticFields().KeyframeSlot;
    }

    const ComponentDescription& CurveWeightFunction::CurveDescription()
    {
        return GetStaticFields().CurveDescription;
    }

    const DescriptionBuilder& CurveWeightFunction::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& CurveWeightFunction::RankAttribute()
    {
        return GetStaticFields().RankAttribute;
    }

    const SlotDescription& CurveWeightFunction::AddendCurveSlot()
    {
        return GetStaticFields().AddendCurveSlot;
    }

    const SlotDescription& CurveWeightFunction::MultiplierCurveSlot()
    {
        return GetStaticFields().MultiplierCurveSlot;
    }

    const ComponentDescription& CurveWeightFunction::Description()
    {
        return GetStaticFields().Description;
    }

    CurveWeightFunction::CurveWeightFunction() = default;

    Curve* CurveWeightFunction::GetAddendCurve() const
    {
        return _addendCurve.get();
    }

    void CurveWeightFunction::SetAddendCurve(std::unique_ptr<Curve> value)
    {
        _addendCurve = std::move(value);
    }

    Curve* CurveWeightFunction::GetMultiplierCurve() const
    {
        return _multiplierCurve.get();
    }

    void CurveWeightFunction::SetMultiplierCurve(std::unique_ptr<Curve> value)
    {
        _multiplierCurve = std::move(value);
    }

    float CurveWeightFunction::GetRank() const
    {
        return _rank;
    }

    void CurveWeightFunction::SetRank(float value)
    {
        _rank = value;
    }

    bool CurveWeightFunction::ConvertsFloat() const
    {
        return true;
    }

    bool CurveWeightFunction::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        if (node.HasAttribute(RankAttribute().GetName()))
        {
            // Port only: the local the C# declares inside the call as out float configuredRank.
            float configuredRank = 0.0f;

            if (!node.ReadFloat(RankAttribute().GetName(), configuredRank))
            {
                return false;
            }

            SetRank(configuredRank);
        }

        // Every child is an AddendCurve or a MultiplierCurve, since the factory refused anything else against the
        // description.
        for (const std::shared_ptr<SpecificationNode>& child : node.GetChildren())
        {
            if (child->GetName() == AddendCurveSlot().GetName())
            {
                // Port only: the local the C# declares inside the call as out Curve? loadedAddendCurve.
                std::unique_ptr<Curve> loadedAddendCurve;

                if (!TryLoadCurve(*child, creationData, loadedAddendCurve))
                {
                    return false;
                }

                SetAddendCurve(std::move(loadedAddendCurve));
            }
            else if (child->GetName() == MultiplierCurveSlot().GetName())
            {
                // Port only: the local the C# declares inside the call as out Curve? loadedMultiplierCurve.
                std::unique_ptr<Curve> loadedMultiplierCurve;

                if (!TryLoadCurve(*child, creationData, loadedMultiplierCurve))
                {
                    return false;
                }

                WarnAboutNegativeKeyframes(*child, *loadedMultiplierCurve, creationData);

                SetMultiplierCurve(std::move(loadedMultiplierCurve));
            }
        }

        return true;
    }

    WeightValues CurveWeightFunction::CalculateFloat(float value)
    {
        float addend = GetAddendCurve() != nullptr ? GetAddendCurve()->Evaluate(value) : 0.0f;
        float multiplier = GetMultiplierCurve() != nullptr ? GetMultiplierCurve()->Evaluate(value) : 1.0f;

        // A negative multiplier would flip the option's weight rather than discourage it, so the curve's output
        // clamps at the veto.
        if (multiplier < 0.0f)
        {
            multiplier = 0.0f;
        }

        return WeightValues(addend, multiplier, GetRank());
    }

    void CurveWeightFunction::WarnAboutNegativeKeyframes(
        const SpecificationNode& curveNode,
        const Curve& curve,
        const AiCreationData& creationData)
    {
        for (const CurveKeyframe& keyframe : curve.GetKeyframes())
        {
            if (keyframe.GetValue() < 0.0f)
            {
                creationData.ReportWarning("Line " + Porting::FormatInvariant(curveNode.GetLineNumber()) + ", the " +
                                           curveNode.GetNameSpelling() +
                                           " element dips below 0 and will be clamped to 0");
                return;
            }
        }
    }

    bool CurveWeightFunction::TryLoadCurve(const SpecificationNode& curveNode, const AiCreationData& creationData,
                                           std::unique_ptr<Curve>& curve)
    {
        curve = nullptr;

        auto loaded = std::make_unique<Curve>();
        // Port: the dictionary compares its float keys by float.Equals and float.GetHashCode, as Dictionary<float, int>
        // does.
        std::unordered_map<float, int, InputHash, InputEquals> linesByInput;

        // Every child is a Keyframe, since the factory refused anything else against the curve's description.
        for (const std::shared_ptr<SpecificationNode>& child : curveNode.GetChildren())
        {
            // Port only: the locals the C# declares inside the calls as out float input and out float value.
            float input = 0.0f;
            float value = 0.0f;

            if (!child->ReadFloat(InputAttribute().GetName(), input) ||
                !child->ReadFloat(ValueAttribute().GetName(), value))
            {
                return false;
            }

            float inTangent = 0.0f;
            float outTangent = 0.0f;

            if (child->HasAttribute(InTangentAttribute().GetName()) &&
                !child->ReadFloat(InTangentAttribute().GetName(), inTangent))
            {
                return false;
            }

            if (child->HasAttribute(OutTangentAttribute().GetName()) &&
                !child->ReadFloat(OutTangentAttribute().GetName(), outTangent))
            {
                return false;
            }

            // Port only: the local the C# declares inside the call as out int firstLine.
            int firstLine = 0;

            if (Porting::TryGetValue(linesByInput, input, firstLine))
            {
                creationData.ReportError("Line " + Porting::FormatInvariant(child->GetLineNumber()) + ", the " +
                                         child->GetNameSpelling() + " element repeats the input " +
                                         Porting::FormatInvariant(input) + " of the " + child->GetNameSpelling() +
                                         " on line " + Porting::FormatInvariant(firstLine));
                return false;
            }

            linesByInput[input] = child->GetLineNumber();

            loaded->AddKeyframe(CurveKeyframe(input, value, inTangent, outTangent));
        }

        bool linear = false;

        if (curveNode.HasAttribute(LinearAttribute().GetName()) &&
            !curveNode.ReadBool(LinearAttribute().GetName(), linear))
        {
            return false;
        }

        if (linear)
        {
            loaded->SetLinearTangents();
        }

        curve = std::move(loaded);
        return true;
    }

    std::string_view CurveWeightFunction::GetTypeName() const
    {
        return "CurveWeightFunction";
    }
}
