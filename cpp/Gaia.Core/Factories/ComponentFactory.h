#pragma once

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "Factories/AiCreationData.h"
#include "Factories/ComponentDescription.h"
#include "Factories/IComponentFactory.h"
#include "Strings/AiString.h"

namespace Gaia::Core::Factories
{
    /// <summary>
    ///     Builds the components of the kind whose abstract base is TBase, looking each specification node's Type up
    ///     among the registered creators and initializing what it constructs.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         A game adds its own components by registering new names, and replaces a built-in by registering that name
    ///         again.
    ///     </para>
    ///     <para>
    ///         The factory constructs and initializes, it does not inject. A component's Init pulls whatever services and
    ///         references it wants from the creation data, so the factory never needs to know one component's needs from
    ///         another's.
    ///     </para>
    /// </remarks>
    /// <seealso>Kevin Dill, "Six Factory System Tricks for Extensibility and Library Reuse", Game AI Pro 3, CRC Press, 2017</seealso>
    /// <typeparam name="TBase">The conceptual abstraction every registered creator builds.</typeparam>
    // Port: TBase derives from IAiComponent, where C# constrains it to class, IAiComponent. A creator hands the factory a
    // component it owns, and the factory hands it on to the caller of TryCreate, or frees it when the element is refused.
    template <typename TBase>
    class ComponentFactory final : public IComponentFactory
    {
    private:
        std::unordered_map<Strings::AiString, std::function<std::unique_ptr<TBase>()>> _creators;
        std::unordered_map<Strings::AiString, ComponentDescription> _descriptions;
        std::vector<std::string> _typeSpellings;
        std::vector<Strings::AiString> _types;

    public:
        // Port only: the defaulted constructor, which the deleted copy below would otherwise hide.
        ComponentFactory() = default;

        // Port only: the deleted copy, since a factory is shared by reference in C#.
        ComponentFactory(const ComponentFactory&) = delete;
        ComponentFactory& operator=(const ComponentFactory&) = delete;

        /// <inheritdoc />
        /// <remarks>A name registered again keeps its place, since only its creator, description and spelling change.</remarks>
        const std::vector<Strings::AiString>& GetTypes() const override;

        /// <inheritdoc />
        const std::vector<std::string>& GetTypeSpellings() const override;

        /// <inheritdoc />
        bool TryGetDescription(Strings::AiString type, const ComponentDescription*& description) const override;

        /// <summary>Registers a creator and its description under a type name, replacing both if that name already had them.</summary>
        /// <param name="type">The Type attribute value that picks this creator, in the spelling a tool writes it.</param>
        /// <param name="creator">Constructs one uninitialized component. The factory runs Init afterward.</param>
        /// <param name="description">
        ///     What the component's element may hold, which the factory holds the element to and a tool
        ///     reads.
        /// </param>
        // Port: the factory keeps a copy of the description.
        void Register(std::string_view type, std::function<std::unique_ptr<TBase>()> creator,
                      const ComponentDescription& description);

        /// <summary>Builds and initializes the component the creation data's node describes.</summary>
        /// <remarks>
        ///     The element is refused for having no Type, then for a Type nothing registered, then for anything its type's
        ///     description does not name. Init runs next, and an Init that fails is refused. Once Init returns true, a slot short
        ///     of its minimum is refused. Where an Init refuses a short slot itself, its sentence is reported rather than the one
        ///     the minimum check writes, since Init runs before the minimums are counted. The description is checked before the
        ///     creator runs, so a refused element constructs nothing. The component is handed out only once every check has
        ///     passed.
        /// </remarks>
        /// <returns>True when the component was built. False after reporting what went wrong.</returns>
        // Port: the caller owns the component handed out. One that is refused after its creator ran is freed here. A
        // component the caller's pointer already held is freed at the start, where the C# only drops the reference.
        bool TryCreate(AiCreationData& creationData, std::unique_ptr<TBase>& component);

    private:
        /// <summary>Reports a creation failure, filed under the node's source name.</summary>
        static void Report(const AiCreationData& creationData, std::string_view message);
    };
}

#include "Factories/ComponentFactory.inl"
