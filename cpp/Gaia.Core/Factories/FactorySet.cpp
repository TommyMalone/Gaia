#include "Factories/FactorySet.h"

#include <memory>
#include <string>

#include "Actions/PauseAction.h"
#include "Actions/SubreasonerAction.h"
#include "Brains/Brain.h"
#include "Options/ConsiderationAndActionOption.h"
#include "Porting/GaiaAssert.h"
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
    using WeightFunctions::WeightFunctionBase;

    FactorySet::FactorySet()
    {
        GetActions().Register(
            "Pause", []() -> std::unique_ptr<ActionBase> { return std::make_unique<PauseAction>(); },
            PauseAction::Description());
        GetActions().Register(
            "Subreasoner", []() -> std::unique_ptr<ActionBase> { return std::make_unique<SubreasonerAction>(); },
            SubreasonerAction::Description());

        // Pending loading: BooleanVariableConsideration registration.
        // Pending loading: DistanceConsideration registration.
        // Pending loading: EntityExistsConsideration registration.
        // Pending loading: ExecutionHistoryConsideration registration.
        // Pending loading: FloatVariableConsideration registration.
        // Pending loading: GroupConsideration registration.
        // Pending loading: IntVariableConsideration registration.
        // Pending loading: StringVariableConsideration registration.
        // Pending loading: TuningConsideration registration.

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
                GAIA_ASSERT(false, "The value " + std::string(ToString(abstraction)) +
                                       " names no conceptual abstraction, so no factory on the set builds it.");
                // Port only: once the assert is compiled out, the set hands back its first factory, which a caller
                // reading the slot's types finds holds none of the slot's kind.
                return GetActions();
        }
    }
}
