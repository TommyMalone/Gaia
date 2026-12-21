#include "Factories/FactorySet.h"

#include <memory>
#include <string>

#include "Considerations/BooleanVariableConsideration.h"
#include "Considerations/DistanceConsideration.h"
#include "Considerations/EntityExistsConsideration.h"
#include "Considerations/ExecutionHistoryConsideration.h"
#include "Considerations/FloatVariableConsideration.h"
#include "Considerations/GroupConsideration.h"
#include "Considerations/IntVariableConsideration.h"
#include "Considerations/StringVariableConsideration.h"
#include "Considerations/TuningConsideration.h"
#include "Options/ConsiderationAndActionOption.h"
#include "Porting/GaiaAssert.h"
#include "Porting/Invariant.h"
#include "Regions/BoxRegion.h"
#include "Regions/CapsuleRegion.h"
#include "Regions/CircleRegion.h"
#include "Regions/ConvexHullRegion.h"
#include "Regions/CylinderRegion.h"
#include "Regions/ExtrudedPolygonRegion.h"
#include "Regions/PolygonRegion.h"
#include "Regions/RectangleRegion.h"
#include "Regions/SectorRegion.h"
#include "Regions/SphereRegion.h"
#include "Targets/ByNameTarget.h"
#include "Targets/PositionTarget.h"
#include "Targets/SelfTarget.h"
#include "WeightFunctions/BooleanWeightFunction.h"
#include "WeightFunctions/ConstantWeightFunction.h"
#include "WeightFunctions/CurveWeightFunction.h"
#include "WeightFunctions/FloatSequenceWeightFunction.h"
#include "WeightFunctions/StringWeightFunction.h"
#include "Actions/PauseAction.h"
#include "Actions/SubreasonerAction.h"
#include "Brains/Brain.h"
#include "Reasoners/DualUtilityReasoner.h"
#include "Reasoners/RuleBasedReasoner.h"
#include "Reasoners/SequenceReasoner.h"

namespace Gaia::Core::Factories
{
    using Actions::ActionBase;
    using Actions::PauseAction;
    using Actions::SubreasonerAction;
    using Considerations::ConsiderationBase;
    using Options::ConsiderationAndActionOption;
    using Options::OptionBase;
    using Reasoners::DualUtilityReasoner;
    using Reasoners::ReasonerBase;
    using Reasoners::RuleBasedReasoner;
    using Reasoners::SequenceReasoner;
    using Regions::RegionBase;
    using Targets::TargetBase;
    using WeightFunctions::BooleanWeightFunction;
    using WeightFunctions::ConstantWeightFunction;
    using WeightFunctions::CurveWeightFunction;
    using WeightFunctions::FloatSequenceWeightFunction;
    using WeightFunctions::StringWeightFunction;
    using WeightFunctions::WeightFunctionBase;

    FactorySet::FactorySet()
    {
        GetActions().Register(
            "Pause", []() -> std::unique_ptr<ActionBase> { return std::make_unique<PauseAction>(); },
            PauseAction::Description());
        GetActions().Register(
            "Subreasoner", []() -> std::unique_ptr<ActionBase> { return std::make_unique<SubreasonerAction>(); },
            SubreasonerAction::Description());

        GetConsiderations().Register(
            "BooleanVariable",
            []() -> std::unique_ptr<ConsiderationBase>
            {
                return std::make_unique<Considerations::BooleanVariableConsideration>();
            },
            Considerations::BooleanVariableConsideration::Description());
        GetConsiderations().Register(
            "Distance",
            []() -> std::unique_ptr<ConsiderationBase>
            {
                return std::make_unique<Considerations::DistanceConsideration>();
            },
            Considerations::DistanceConsideration::Description());
        GetConsiderations().Register(
            "EntityExists",
            []() -> std::unique_ptr<ConsiderationBase>
            {
                return std::make_unique<Considerations::EntityExistsConsideration>();
            },
            Considerations::EntityExistsConsideration::Description());
        GetConsiderations().Register(
            "ExecutionHistory",
            []() -> std::unique_ptr<ConsiderationBase>
            {
                return std::make_unique<Considerations::ExecutionHistoryConsideration>();
            },
            Considerations::ExecutionHistoryConsideration::Description());
        GetConsiderations().Register(
            "FloatVariable",
            []() -> std::unique_ptr<ConsiderationBase>
            {
                return std::make_unique<Considerations::FloatVariableConsideration>();
            },
            Considerations::FloatVariableConsideration::Description());
        GetConsiderations().Register(
            "Group",
            []() -> std::unique_ptr<ConsiderationBase>
            {
                return std::make_unique<Considerations::GroupConsideration>();
            },
            Considerations::GroupConsideration::Description());
        GetConsiderations().Register(
            "IntVariable",
            []() -> std::unique_ptr<ConsiderationBase>
            {
                return std::make_unique<Considerations::IntVariableConsideration>();
            },
            Considerations::IntVariableConsideration::Description());
        GetConsiderations().Register(
            "StringVariable",
            []() -> std::unique_ptr<ConsiderationBase>
            {
                return std::make_unique<Considerations::StringVariableConsideration>();
            },
            Considerations::StringVariableConsideration::Description());
        GetConsiderations().Register(
            "Tuning",
            []() -> std::unique_ptr<ConsiderationBase>
            {
                return std::make_unique<Considerations::TuningConsideration>();
            },
            Considerations::TuningConsideration::Description());

        GetOptions().Register(
            "ConsiderationAndAction",
            []() -> std::unique_ptr<OptionBase> { return std::make_unique<ConsiderationAndActionOption>(); },
            ConsiderationAndActionOption::Description());

        GetReasoners().Register(
            "DualUtility", []() -> std::unique_ptr<ReasonerBase> { return std::make_unique<DualUtilityReasoner>(); },
            DualUtilityReasoner::Description());
        GetReasoners().Register(
            "RuleBased", []() -> std::unique_ptr<ReasonerBase> { return std::make_unique<RuleBasedReasoner>(); },
            RuleBasedReasoner::Description());
        GetReasoners().Register(
            "Sequence", []() -> std::unique_ptr<ReasonerBase> { return std::make_unique<SequenceReasoner>(); },
            SequenceReasoner::Description());

        GetRegions().Register(
            "Box",
            []() -> std::unique_ptr<RegionBase> { return std::make_unique<Regions::BoxRegion>(); },
            Regions::BoxRegion::Description());
        GetRegions().Register(
            "Capsule",
            []() -> std::unique_ptr<RegionBase> { return std::make_unique<Regions::CapsuleRegion>(); },
            Regions::CapsuleRegion::Description());
        GetRegions().Register(
            "Circle",
            []() -> std::unique_ptr<RegionBase> { return std::make_unique<Regions::CircleRegion>(); },
            Regions::CircleRegion::Description());
        GetRegions().Register(
            "ConvexHull",
            []() -> std::unique_ptr<RegionBase> { return std::make_unique<Regions::ConvexHullRegion>(); },
            Regions::ConvexHullRegion::Description());
        GetRegions().Register(
            "Cylinder",
            []() -> std::unique_ptr<RegionBase> { return std::make_unique<Regions::CylinderRegion>(); },
            Regions::CylinderRegion::Description());
        GetRegions().Register(
            "ExtrudedPolygon",
            []() -> std::unique_ptr<RegionBase> { return std::make_unique<Regions::ExtrudedPolygonRegion>(); },
            Regions::ExtrudedPolygonRegion::Description());
        GetRegions().Register(
            "Polygon",
            []() -> std::unique_ptr<RegionBase> { return std::make_unique<Regions::PolygonRegion>(); },
            Regions::PolygonRegion::Description());
        GetRegions().Register(
            "Rectangle",
            []() -> std::unique_ptr<RegionBase> { return std::make_unique<Regions::RectangleRegion>(); },
            Regions::RectangleRegion::Description());
        GetRegions().Register(
            "Sector",
            []() -> std::unique_ptr<RegionBase> { return std::make_unique<Regions::SectorRegion>(); },
            Regions::SectorRegion::Description());
        GetRegions().Register(
            "Sphere",
            []() -> std::unique_ptr<RegionBase> { return std::make_unique<Regions::SphereRegion>(); },
            Regions::SphereRegion::Description());

        GetTargets().Register(
            "ByName",
            []() -> std::unique_ptr<TargetBase> { return std::make_unique<Targets::ByNameTarget>(); },
            Targets::ByNameTarget::Description());
        GetTargets().Register(
            "Position",
            []() -> std::unique_ptr<TargetBase> { return std::make_unique<Targets::PositionTarget>(); },
            Targets::PositionTarget::Description());
        GetTargets().Register(
            "Self",
            []() -> std::unique_ptr<TargetBase> { return std::make_unique<Targets::SelfTarget>(); },
            Targets::SelfTarget::Description());

        GetWeightFunctions().Register(
            "Constant",
            []() -> std::unique_ptr<WeightFunctionBase> { return std::make_unique<ConstantWeightFunction>(); },
            ConstantWeightFunction::Description());
        GetWeightFunctions().Register(
            "Boolean",
            []() -> std::unique_ptr<WeightFunctionBase> { return std::make_unique<BooleanWeightFunction>(); },
            BooleanWeightFunction::Description());
        GetWeightFunctions().Register(
            "String",
            []() -> std::unique_ptr<WeightFunctionBase> { return std::make_unique<StringWeightFunction>(); },
            StringWeightFunction::Description());
        GetWeightFunctions().Register(
            "FloatSequence",
            []() -> std::unique_ptr<WeightFunctionBase> { return std::make_unique<FloatSequenceWeightFunction>(); },
            FloatSequenceWeightFunction::Description());
        GetWeightFunctions().Register(
            "Curve",
            []() -> std::unique_ptr<WeightFunctionBase> { return std::make_unique<CurveWeightFunction>(); },
            CurveWeightFunction::Description());
    }

    ComponentFactory<ActionBase>& FactorySet::GetActions()
    {
        return _actions;
    }

    ComponentFactory<ConsiderationBase>& FactorySet::GetConsiderations()
    {
        return _considerations;
    }

    ComponentFactory<OptionBase>& FactorySet::GetOptions()
    {
        return _options;
    }

    ComponentFactory<ReasonerBase>& FactorySet::GetReasoners()
    {
        return _reasoners;
    }

    ComponentFactory<RegionBase>& FactorySet::GetRegions()
    {
        return _regions;
    }

    ComponentFactory<TargetBase>& FactorySet::GetTargets()
    {
        return _targets;
    }

    ComponentFactory<WeightFunctionBase>& FactorySet::GetWeightFunctions()
    {
        return _weightFunctions;
    }

    const ComponentDescription& FactorySet::GetRoot() const
    {
        return Brains::Brain::Description();
    }

    IComponentFactory& FactorySet::Factory(ConceptualAbstraction abstraction)
    {
        switch (abstraction)
        {
            case ConceptualAbstraction::Actions:
                return GetActions();
            case ConceptualAbstraction::Considerations:
                return GetConsiderations();
            case ConceptualAbstraction::Options:
                return GetOptions();
            case ConceptualAbstraction::Reasoners:
                return GetReasoners();
            case ConceptualAbstraction::Regions:
                return GetRegions();
            case ConceptualAbstraction::Targets:
                return GetTargets();
            case ConceptualAbstraction::WeightFunctions:
                return GetWeightFunctions();
            default:
                // Port: the value is written as its number, as C# writes a value outside the enumeration, since
                // ToString gives the empty text for one.
                GAIA_ASSERT(false, "The value " + Porting::FormatInvariant(static_cast<int>(abstraction)) +
                                       " names no conceptual abstraction, so no factory on the set builds it.");
                // Port only: once the assert is compiled out, the set hands back its first factory, which a caller
                // reading the slot's types finds holds none of the slot's kind.
                return GetActions();
        }
    }
}
