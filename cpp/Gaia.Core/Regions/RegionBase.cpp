#include "Regions/RegionBase.h"

#include <cmath>

#include "Factories/AiCreationData.h"
#include "Factories/ConceptualAbstraction.h"
#include "Factories/FactorySet.h"
#include "Porting/Invariant.h"
#include "Porting/Numbers.h"
#include "Specifications/SpecificationNode.h"
#include "Spatial/MathHelpers.h"

namespace Gaia::Core::Regions
{
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Factories::SlotDescription;
    using Services::Random::IRandomSource;
    using Spatial::MathHelpers;
    using Spatial::Rotation;
    using Spatial::Transform;
    using Spatial::Vector3;
    using Specifications::SpecificationNode;
    using Targets::TargetBase;

    struct RegionBase::StaticFields
    {
        AttributeDescription OriginAttribute = AttributeDescription::Optional(
            "Origin", "Origin", AttributeKind::Vector3, "(0, 0, 0)",
            "Where the shape's (0, 0, 0) is, in its parent transform's coordinates while it follows an OriginTarget, or "
            "else in the world.");

        AttributeDescription RotationAttribute = AttributeDescription::Optional(
            "Rotation", "Rotation", AttributeKind::Rotation, "(0, 0, 0)",
            "How the shape is turned, as pitch, yaw and roll in degrees, pitch positive toward the ground, yaw positive to "
            "the right and roll positive raising its right side, relative to its parent transform while it follows an "
            "OriginTarget without AbsoluteRotation, or else in the world.");

        AttributeDescription ScaleAttribute = AttributeDescription::Optional(
            "Scale", "Scale", AttributeKind::Vector3, "(1, 1, 1)",
            "How the shape is stretched along its own right, up and forward, multiplied by its parent transform's scale "
            "while it follows an OriginTarget without AbsoluteScale. An uneven Scale stretches a round shape into an ellipse "
            "or an ellipsoid, and a negative component mirrors the shape.");

        AttributeDescription AbsoluteRotationAttribute = AttributeDescription::Optional(
            "AbsoluteRotation", "AbsoluteRotation", AttributeKind::Bool, "false",
            "Whether the shape keeps its Rotation relative to the world while it follows an OriginTarget, rather than "
            "turning with its parent transform.");

        AttributeDescription AbsoluteScaleAttribute = AttributeDescription::Optional(
            "AbsoluteScale", "AbsoluteScale", AttributeKind::Bool, "false",
            "Whether the shape keeps its Scale as its whole scale while it follows an OriginTarget, rather than stretching "
            "with its parent transform.");

        SlotDescription OriginTargetSlot = SlotDescription("OriginTarget", "OriginTarget", ConceptualAbstraction::Targets,
                                                           0, 1);
    };

    const RegionBase::StaticFields& RegionBase::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const AttributeDescription& RegionBase::OriginAttribute()
    {
        return GetStaticFields().OriginAttribute;
    }

    const AttributeDescription& RegionBase::RotationAttribute()
    {
        return GetStaticFields().RotationAttribute;
    }

    const AttributeDescription& RegionBase::ScaleAttribute()
    {
        return GetStaticFields().ScaleAttribute;
    }

    const AttributeDescription& RegionBase::AbsoluteRotationAttribute()
    {
        return GetStaticFields().AbsoluteRotationAttribute;
    }

    const AttributeDescription& RegionBase::AbsoluteScaleAttribute()
    {
        return GetStaticFields().AbsoluteScaleAttribute;
    }

    const SlotDescription& RegionBase::OriginTargetSlot()
    {
        return GetStaticFields().OriginTargetSlot;
    }

    RegionBase::RegionBase() = default;

    RegionBase::~RegionBase() = default;

    Vector3 RegionBase::GetOrigin() const
    {
        return _transform.GetOrigin();
    }

    void RegionBase::SetOrigin(Vector3 value)
    {
        _transform = _transform.WithOrigin(value);
    }

    Rotation RegionBase::GetRotation() const
    {
        return _transform.GetRotation();
    }

    void RegionBase::SetRotation(Rotation value)
    {
        _transform = Transform(_transform.GetOrigin(), value, _transform.GetScale());
    }

    Vector3 RegionBase::GetScale() const
    {
        return _transform.GetScale();
    }

    void RegionBase::SetScale(Vector3 value)
    {
        _transform = Transform(_transform.GetOrigin(), _transform.GetRotation(), value);
        _ownTolerance = TolerancesFor(value);
        SetToleranceAlongAxes(_ownTolerance);
    }

    bool RegionBase::GetAbsoluteRotation() const
    {
        return _absoluteRotation;
    }

    void RegionBase::SetAbsoluteRotation(bool value)
    {
        _absoluteRotation = value;
    }

    bool RegionBase::GetAbsoluteScale() const
    {
        return _absoluteScale;
    }

    void RegionBase::SetAbsoluteScale(bool value)
    {
        _absoluteScale = value;
    }

    TargetBase* RegionBase::GetOriginTarget() const
    {
        return _originTarget.get();
    }

    void RegionBase::SetOriginTarget(std::unique_ptr<TargetBase> value)
    {
        _originTarget = std::move(value);
    }

    IRandomSource& RegionBase::GetRandomSource() const
    {
        return *_randomSource;
    }

    void RegionBase::SetRandomSource(IRandomSource& value)
    {
        _randomSource = &value;
    }

    Vector3 RegionBase::GetToleranceAlongAxes() const
    {
        return _toleranceAlongAxes;
    }

    void RegionBase::SetToleranceAlongAxes(Vector3 value)
    {
        _toleranceAlongAxes = value;
    }

    float RegionBase::GetToleranceInAnyDirection() const
    {
        return Porting::Max(Porting::Max(GetToleranceAlongAxes().GetX(), GetToleranceAlongAxes().GetY()),
                            GetToleranceAlongAxes().GetZ());
    }

    bool RegionBase::Init(AiCreationData& creationData)
    {
        SetRandomSource(creationData.GetRandomSource());

        SpecificationNode& node = creationData.GetNode();

        Vector3 origin = Vector3::Zero;
        Rotation rotation = Rotation::Identity;
        Vector3 scale = Vector3(1.0f, 1.0f, 1.0f);
        bool absoluteRotation = false;
        bool absoluteScale = false;

        if (node.HasAttribute(OriginAttribute().GetName()) && !node.ReadVector3(OriginAttribute().GetName(), origin))
        {
            return false;
        }

        if (node.HasAttribute(RotationAttribute().GetName()) &&
            !node.ReadRotation(RotationAttribute().GetName(), rotation))
        {
            return false;
        }

        if (node.HasAttribute(ScaleAttribute().GetName()))
        {
            if (!node.ReadVector3(ScaleAttribute().GetName(), scale))
            {
                return false;
            }

            if (scale.GetX() == 0.0f || scale.GetY() == 0.0f || scale.GetZ() == 0.0f)
            {
                creationData.ReportError("Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " +
                                         node.GetNameSpelling() +
                                         " element's Scale attribute has a zero component, which leaves the shape "
                                         "containing nothing");
                return false;
            }
        }

        if (node.HasAttribute(AbsoluteRotationAttribute().GetName()) &&
            !node.ReadBool(AbsoluteRotationAttribute().GetName(), absoluteRotation))
        {
            return false;
        }

        if (node.HasAttribute(AbsoluteScaleAttribute().GetName()) &&
            !node.ReadBool(AbsoluteScaleAttribute().GetName(), absoluteScale))
        {
            return false;
        }

        // Port only: the local the C# declares inside the call as out TargetBase? originTarget.
        std::unique_ptr<TargetBase> originTarget;

        if (!LoadOriginTarget(creationData, originTarget))
        {
            return false;
        }

        SetOrigin(origin);
        SetRotation(rotation);
        SetScale(scale);
        SetAbsoluteRotation(absoluteRotation);
        SetAbsoluteScale(absoluteScale);
        SetOriginTarget(std::move(originTarget));

        return OnInit(creationData);
    }

    DescriptionBuilder RegionBase::DescribeShape(std::string_view summary)
    {
        // Port: the builder is moved out of the chain, since it is never copied.
        return std::move(DescriptionBuilder(ConceptualAbstraction::Regions, summary)
                             .Add(OriginAttribute())
                             .Add(RotationAttribute())
                             .Add(ScaleAttribute())
                             .Add(AbsoluteRotationAttribute())
                             .Add(AbsoluteScaleAttribute())
                             .Add(OriginTargetSlot()));
    }

    bool RegionBase::OnInit([[maybe_unused]] AiCreationData& creationData)
    {
        return true;
    }

    bool RegionBase::LoadOriginTarget(AiCreationData& creationData, std::unique_ptr<TargetBase>& originTarget)
    {
        SpecificationNode& node = creationData.GetNode();

        originTarget = nullptr;

        for (const std::shared_ptr<SpecificationNode>& child : node.GetChildren())
        {
            if (child->GetName() != OriginTargetSlot().GetName())
            {
                continue;
            }

            // Port: the child's creation data is a named local, since TryCreate takes it by reference.
            AiCreationData childData = creationData.ForChild(*child);

            if (!creationData.GetFactories().GetTargets().TryCreate(childData, originTarget))
            {
                return false;
            }
        }

        return true;
    }

    bool RegionBase::IsInRegion(Vector3 position)
    {
        // Port only: the local the C# declares inside the call as out Transform world.
        Transform world;
        return TryGetWorldTransform(world) && IsInShape(world.ToLocal(position));
    }

    bool RegionBase::TryGetRandomPosition(Vector3& position)
    {
        // Port only: the locals the C# declares inside the calls as out Transform world and out Vector3 local.
        Transform world;
        Vector3 local;
        if (!TryGetWorldTransform(world) || !TryGetRandomLocalPosition(local))
        {
            position = Vector3::Zero;

            return false;
        }

        position = world.ToWorld(local);

        return true;
    }

    bool RegionBase::TryRejectionSample(Vector3 min, Vector3 max, Vector3& local)
    {
        for (int attempt = 0; attempt < MathHelpers::MaxSampleAttempts; attempt++)
        {
            local = MathHelpers::RandomInBox(GetRandomSource(), min, max);

            if (IsInShape(local))
            {
                return true;
            }
        }

        local = Vector3::Zero;

        return false;
    }

    bool RegionBase::TryGetWorldTransform(Transform& world)
    {
        if (GetOriginTarget() == nullptr)
        {
            world = _transform;
        }
        else
        {
            // Port only: the local the C# declares inside the call as out Transform target.
            Transform target;
            if (!GetOriginTarget()->TryGetTransform(target))
            {
                world = Transform();

                return false;
            }

            // Under either flag the origin still swings and stretches with the target, and only the rotation or
            // the scale stays the shape's own.
            world = Transform(target.ToWorld(_transform.GetOrigin()),
                              GetAbsoluteRotation() ? _transform.GetRotation()
                                                    : target.ToWorldRotation(_transform.GetRotation()),
                              GetAbsoluteScale() ? _transform.GetScale() : target.ToWorldScale(_transform.GetScale()));
        }

        if (world.GetScale().GetX() == 0.0f || world.GetScale().GetY() == 0.0f || world.GetScale().GetZ() == 0.0f)
        {
            world = Transform();

            return false;
        }

        SetToleranceAlongAxes(GetOriginTarget() != nullptr && !GetAbsoluteScale() ? TolerancesFor(world.GetScale())
                                                                                   : _ownTolerance);

        return true;
    }

    Vector3 RegionBase::TolerancesFor(Vector3 scale)
    {
        return Vector3(ToleranceAlong(scale.GetX()), ToleranceAlong(scale.GetY()), ToleranceAlong(scale.GetZ()));
    }

    float RegionBase::ToleranceAlong(float scale)
    {
        return scale == 0.0f ? 0.0f : BoundaryTolerance / Porting::Abs(scale);
    }

    PolygonRegionBase* RegionBase::AsPolygonRegionBase()
    {
        return nullptr;
    }
}
