#pragma once

#include <string_view>

#include "Actions/ActionBase.h"
#include "Considerations/ConsiderationBase.h"
#include "Factories/ComponentDescription.h"
#include "Factories/ComponentFactory.h"
#include "Factories/ConceptualAbstraction.h"
#include "Factories/IComponentFactory.h"
#include "Options/OptionBase.h"
#include "Reasoners/ReasonerBase.h"
#include "Regions/RegionBase.h"
#include "Targets/TargetBase.h"
#include "WeightFunctions/WeightFunctionBase.h"

namespace Gaia::Core::Factories
{
    /// <summary>
    ///     One factory per kind of component, the single thing creation data carries so any component can build children
    ///     of any kind.
    /// </summary>
    /// <remarks>A game registers its own components on the factory of their kind before loading begins.</remarks>
    /// <seealso>Kevin Dill, "Six Factory System Tricks for Extensibility and Library Reuse", Game AI Pro 3, CRC Press, 2017</seealso>
    class FactorySet final
    {
    public:
        /// <summary>The name of a document's root element, which <see cref="GaiaLoader" /> holds every root to.</summary>
        static constexpr std::string_view RootName = "Brain";

        /// <summary>Creates a set with every built-in component registered.</summary>
        FactorySet();

        // Port only: the deleted copy, since a set is shared by reference in C#.
        FactorySet(const FactorySet&) = delete;
        FactorySet& operator=(const FactorySet&) = delete;

        /// <summary>Builds the actions options run.</summary>
        ComponentFactory<Actions::ActionBase>& GetActions();

        /// <summary>Builds the considerations that score options.</summary>
        ComponentFactory<Considerations::ConsiderationBase>& GetConsiderations();

        /// <summary>Builds the options reasoners choose among.</summary>
        ComponentFactory<Options::OptionBase>& GetOptions();

        /// <summary>Builds the reasoners that decide.</summary>
        ComponentFactory<Reasoners::ReasonerBase>& GetReasoners();

        /// <summary>Builds the regions that answer containment and sampling.</summary>
        ComponentFactory<Regions::RegionBase>& GetRegions();

        /// <summary>Builds the targets considerations and actions point at.</summary>
        ComponentFactory<Targets::TargetBase>& GetTargets();

        /// <summary>Builds the weight functions considerations convert through.</summary>
        ComponentFactory<WeightFunctions::WeightFunctionBase>& GetWeightFunctions();

        /// <summary>
        ///     Describes the Brain element, the document's root, which no factory builds and which holds one Reasoner at
        ///     most.
        /// </summary>
        const ComponentDescription& GetRoot() const;

        /// <summary>
        ///     The factory of the given conceptual abstraction, the same object as the property named for it, for a caller
        ///     that holds a <see cref="SlotDescription.GetAbstraction" /> and asks what may fill the slot.
        /// </summary>
        /// <exception cref="GAIA_ASSERT">The value names no conceptual abstraction.</exception>
        IComponentFactory& Factory(ConceptualAbstraction abstraction);

    private:
        // Backing fields of the auto-properties above.
        ComponentFactory<Actions::ActionBase> _actions;
        ComponentFactory<Considerations::ConsiderationBase> _considerations;
        ComponentFactory<Options::OptionBase> _options;
        ComponentFactory<Reasoners::ReasonerBase> _reasoners;
        ComponentFactory<Regions::RegionBase> _regions;
        ComponentFactory<Targets::TargetBase> _targets;
        ComponentFactory<WeightFunctions::WeightFunctionBase> _weightFunctions;
    };
}
