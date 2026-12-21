#pragma once

#include <string>
#include <vector>

#include "Strings/AiString.h"

namespace Gaia::Core::Factories
{
    class ComponentDescription;

    /// <summary>
    ///     What every <see cref="ComponentFactory{TBase}" /> says about the types it holds, whatever it builds, so a
    ///     caller holding a <see cref="ConceptualAbstraction" /> reaches the factory through <see cref="FactorySet.Factory" />
    ///     without knowing its base type.
    /// </summary>
    class IComponentFactory
    {
    public:
        // Port only: the virtual destructor of an interface.
        virtual ~IComponentFactory() = default;

        /// <summary>The registered type names, in the order they were first registered.</summary>
        virtual const std::vector<Strings::AiString>& GetTypes() const = 0;

        /// <summary>
        ///     The registered type names in the order of <see cref="GetTypes" />, as each was spelled at its latest
        ///     registration.
        /// </summary>
        /// <remarks>
        ///     An <see cref="AiString" /> keeps no spelling of its own. Its Text is whatever casing the string table met
        ///     first, so a tool that writes a Type into a document reads the spelling here.
        /// </remarks>
        virtual const std::vector<std::string>& GetTypeSpellings() const = 0;

        /// <summary>Reports the description registered under a type name.</summary>
        /// <returns>True when the name is registered. False, with a null description, when it is not.</returns>
        // Port: the description is handed out as a pointer to the copy the factory holds. A later registration of the
        // same name overwrites that copy in place, so a caller that keeps the pointer reads the new description, where a
        // C# caller keeps the old one.
        virtual bool TryGetDescription(Strings::AiString type, const ComponentDescription*& description) const = 0;

    protected:
        // Port only: the defaulted constructor and copy, which an interface leaves to the class that implements it.
        IComponentFactory() = default;
        IComponentFactory(const IComponentFactory&) = default;
        IComponentFactory& operator=(const IComponentFactory&) = default;
    };
}
