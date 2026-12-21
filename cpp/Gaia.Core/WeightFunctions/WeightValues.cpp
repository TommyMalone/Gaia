#include "WeightFunctions/WeightValues.h"

#include "Factories/AttributeKind.h"
#include "Factories/SlotDescription.h"
#include "Porting/Invariant.h"
#include "Porting/Numbers.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::WeightFunctions
{
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::SlotDescription;
    using Specifications::SpecificationNode;

    struct WeightValues::StaticFields
    {
        AttributeDescription AddendAttribute = AttributeDescription::Optional(
            "Addend", "Addend", AttributeKind::Float, Number(Neutral.GetAddend()),
            "How much the option is wanted. Summed with the option's other addends.");

        AttributeDescription MultiplierAttribute = AttributeDescription::Optional(
            "Multiplier", "Multiplier", AttributeKind::Float, Number(Neutral.GetMultiplier()),
            "How much of what the addends asked for is allowed, 0 or more. Multiplied with the option's other "
            "multipliers.");

        AttributeDescription RankAttribute = AttributeDescription::Optional(
            "Rank", "Rank", AttributeKind::Float, std::nullopt,
            "The tier the option is put in, where a higher tier beats every lower one. Absent, the lowest tier.");

        AttributeDescription VetoAttribute = AttributeDescription::Optional(
            "Veto", "Veto", AttributeKind::Bool, "false", "True to rule the option out whatever else is reported.");

        std::vector<AttributeDescription> Attributes = std::vector<AttributeDescription>{
            AddendAttribute, MultiplierAttribute, RankAttribute, VetoAttribute};

        ComponentDescription Description =
            ComponentDescription("One set of weight values.", Attributes, std::vector<SlotDescription>());
    };

    const WeightValues::StaticFields& WeightValues::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    float WeightValues::GetAddend() const
    {
        return _addend;
    }

    float WeightValues::GetMultiplier() const
    {
        return _multiplier;
    }

    float WeightValues::GetRank() const
    {
        return _rank;
    }

    WeightValues::WeightValues() : _addend(0.0f), _multiplier(0.0f), _rank(0.0f)
    {
    }


    constinit const WeightValues WeightValues::Neutral = WeightValues(0.0f, 1.0f, NoRank);

    constinit const WeightValues WeightValues::Vetoed = WeightValues(0.0f, 0.0f, NoRank);

    const AttributeDescription& WeightValues::AddendAttribute()
    {
        return GetStaticFields().AddendAttribute;
    }

    const AttributeDescription& WeightValues::MultiplierAttribute()
    {
        return GetStaticFields().MultiplierAttribute;
    }

    const AttributeDescription& WeightValues::RankAttribute()
    {
        return GetStaticFields().RankAttribute;
    }

    const AttributeDescription& WeightValues::VetoAttribute()
    {
        return GetStaticFields().VetoAttribute;
    }

    const std::vector<AttributeDescription>& WeightValues::Attributes()
    {
        return GetStaticFields().Attributes;
    }

    const ComponentDescription& WeightValues::Description()
    {
        return GetStaticFields().Description;
    }

    std::vector<AttributeDescription> WeightValues::DescribeAttributes(WeightValues defaults)
    {
        std::optional<std::string> rankText =
            defaults.GetRank() == NoRank ? std::nullopt : std::optional<std::string>(Number(defaults.GetRank()));

        return std::vector<AttributeDescription>{
            AddendAttribute().WithDefault(Number(defaults.GetAddend())),
            MultiplierAttribute().WithDefault(Number(defaults.GetMultiplier())), RankAttribute().WithDefault(rankText),
            VetoAttribute(),
        };
    }

    std::string WeightValues::Number(float value)
    {
        return Porting::FormatInvariant(value);
    }

    bool WeightValues::TryRead(const SpecificationNode& node, WeightValues& values)
    {
        return TryRead(node, Neutral, values);
    }

    bool WeightValues::TryRead(const SpecificationNode& node, WeightValues defaults, WeightValues& values)
    {
        values = defaults;

        float addend = defaults.GetAddend();
        float multiplier = defaults.GetMultiplier();
        float rank = defaults.GetRank();

        if (node.HasAttribute(AddendAttribute().GetName()) && !node.ReadFloat(AddendAttribute().GetName(), addend))
        {
            return false;
        }

        if (node.HasAttribute(MultiplierAttribute().GetName()))
        {
            if (!node.ReadFloat(MultiplierAttribute().GetName(), multiplier))
            {
                return false;
            }

            if (multiplier < 0.0f)
            {
                // Port only: the local the C# declares inside the call as out string multiplierText.
                std::string multiplierText;
                node.TryGetString(MultiplierAttribute().GetName(), multiplierText);
                node.ReportMalformed(MultiplierAttribute().GetName(), multiplierText, "0 or above");
                return false;
            }
        }

        if (node.HasAttribute(RankAttribute().GetName()) && !node.ReadFloat(RankAttribute().GetName(), rank))
        {
            return false;
        }

        if (node.HasAttribute(VetoAttribute().GetName()))
        {
            // Port only: the local the C# declares inside the call as out bool veto.
            bool veto = false;

            if (!node.ReadBool(VetoAttribute().GetName(), veto))
            {
                return false;
            }

            if (node.HasAttribute(MultiplierAttribute().GetName()))
            {
                node.ReportConflict(VetoAttribute().GetName(), MultiplierAttribute().GetName());
                return false;
            }

            if (veto)
            {
                multiplier = 0.0f;
            }
        }

        values = WeightValues(addend, multiplier, rank);
        return true;
    }

    bool WeightValues::Equals(WeightValues other) const
    {
        return Porting::Equals(GetAddend(), other.GetAddend()) &&
               Porting::Equals(GetMultiplier(), other.GetMultiplier()) && Porting::Equals(GetRank(), other.GetRank());
    }

    int WeightValues::GetHashCode() const
    {
        return Porting::CombineHashCodes(
            Porting::CombineHashCodes(Porting::GetHashCode(GetAddend()), Porting::GetHashCode(GetMultiplier())),
            Porting::GetHashCode(GetRank()));
    }

    bool operator==(WeightValues left, WeightValues right)
    {
        return left.Equals(right);
    }

    bool operator!=(WeightValues left, WeightValues right)
    {
        return !left.Equals(right);
    }

    std::string WeightValues::ToString() const
    {
        return "Addend " + Porting::FormatInvariant(GetAddend()) + ", Multiplier " +
               Porting::FormatInvariant(GetMultiplier()) + ", Rank " + Porting::FormatInvariant(GetRank());
    }
}
