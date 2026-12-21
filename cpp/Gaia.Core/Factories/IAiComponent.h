#pragma once

#include <string_view>

namespace Gaia::Core::Factories
{
    class AiCreationData;

    /// <summary>
    ///     What every factory-created component can do, load its own configuration from creation data. A conceptual
    ///     abstraction is one of the kinds of component a brain is composed from, reasoner, option, consideration, action,
    ///     weight function, target and region, each with an abstract base and a factory of its own. The abstract bases
    ///     implement this, which is what lets one <see cref="ComponentFactory{TBase}" /> construct and initialize any of them.
    /// </summary>
    /// <seealso>Kevin Dill, "Six Factory System Tricks for Extensibility and Library Reuse", Game AI Pro 3, CRC Press, 2017</seealso>
    class IAiComponent
    {
    public:
        // Port only: the virtual destructor, since a factory hands a component out through its base.
        virtual ~IAiComponent() = default;

        /// <summary>Loads the component's configuration from the given creation data.</summary>
        /// <returns>True if the configuration was loaded successfully.</returns>
        virtual bool Init(AiCreationData& creationData) = 0;

        // Port only: GetTypeName, the component's C# type name, which a message that prints GetType().Name prints. The
        // port has no RTTI, so every concrete class answers its own name.
        virtual std::string_view GetTypeName() const = 0;

    protected:
        // Port only: the defaulted constructor and copy, which an interface leaves to the class that implements it.
        IAiComponent() = default;
        IAiComponent(const IAiComponent&) = default;
        IAiComponent& operator=(const IAiComponent&) = default;
    };
}
