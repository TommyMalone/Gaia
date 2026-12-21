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

namespace Gaia::Core::Factories
{
    using Actions::ActionBase;
    using Considerations::ConsiderationBase;
    using Options::ConsiderationAndActionOption;
    using Options::OptionBase;
    using Reasoners::ReasonerBase;
    using Regions::RegionBase;
    using Targets::TargetBase;
    using WeightFunctions::WeightFunctionBase;

    FactorySet::FactorySet()
    {
        // Pending loading: PauseAction registration.
        // Pending loading: SubreasonerAction registration.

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

        // Pending loading: DualUtilityReasoner registration.
        // Pending loading: RuleBasedReasoner registration.
        // Pending loading: SequenceReasoner registration.

        // Pending loading: BoxRegion registration.
        // Pending loading: CapsuleRegion registration.
        // Pending loading: CircleRegion registration.
        // Pending loading: ConvexHullRegion registration.
        // Pending loading: CylinderRegion registration.
        // Pending loading: ExtrudedPolygonRegion registration.
        // Pending loading: PolygonRegion registration.
        // Pending loading: RectangleRegion registration.
        // Pending loading: SectorRegion registration.
        // Pending loading: SphereRegion registration.

        // Pending loading: ByNameTarget registration.
        // Pending loading: PositionTarget registration.
        // Pending loading: SelfTarget registration.

        // Pending loading: ConstantWeightFunction registration.
        // Pending loading: BooleanWeightFunction registration.
        // Pending loading: StringWeightFunction registration.
        // Pending loading: FloatSequenceWeightFunction registration.
        // Pending loading: CurveWeightFunction registration.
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
                GAIA_ASSERT(false, "The value " + std::string(ToString(abstraction)) +
                                       " names no conceptual abstraction, so no factory on the set builds it.");
                // Port only: once the assert is compiled out, the set hands back its first factory, which a caller
                // reading the slot's types finds holds none of the slot's kind.
                return GetActions();
        }
    }
}
