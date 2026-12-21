#include "Factories/ComponentFactory.h"

#include <algorithm>

#include "Porting/GaiaAssert.h"
#include "Porting/Invariant.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Factories
{
    template <typename TBase>
    inline const std::vector<Strings::AiString>& ComponentFactory<TBase>::GetTypes() const
    {
        return _types;
    }

    template <typename TBase>
    inline const std::vector<std::string>& ComponentFactory<TBase>::GetTypeSpellings() const
    {
        return _typeSpellings;
    }

    template <typename TBase>
    inline bool ComponentFactory<TBase>::TryGetDescription(Strings::AiString type,
                                                           const ComponentDescription*& description) const
    {
        // Port: Dictionary.TryGetValue, handing out the address of the description the map holds.
        auto found = _descriptions.find(type);
        description = found == _descriptions.end() ? nullptr : &found->second;
        return found != _descriptions.end();
    }

    template <typename TBase>
    inline void ComponentFactory<TBase>::Register(std::string_view type,
                                                  std::function<std::unique_ptr<TBase>()> creator,
                                                  const ComponentDescription& description)
    {
        Strings::AiString name = type;
        // Port: List.IndexOf, the first index holding the name, or -1.
        auto position = std::find(_types.begin(), _types.end(), name);
        int index = position == _types.end() ? -1 : static_cast<int>(position - _types.begin());

        if (index < 0)
        {
            _types.push_back(name);
            _typeSpellings.emplace_back(type);
        }
        else
        {
            _typeSpellings[static_cast<std::size_t>(index)] = type;
        }

        _creators.insert_or_assign(name, std::move(creator));
        _descriptions.insert_or_assign(name, description);
    }

    template <typename TBase>
    inline bool ComponentFactory<TBase>::TryCreate(AiCreationData& creationData, std::unique_ptr<TBase>& component)
    {
        component = nullptr;

        Specifications::SpecificationNode& node = creationData.GetNode();

        if (node.GetType().IsEmpty())
        {
            Report(creationData, "Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " +
                                     node.GetNameSpelling() + " element has no Type attribute");
            return false;
        }

        // Port: Dictionary.TryGetValue, reading the creator the map holds in place.
        auto foundCreator = _creators.find(node.GetType());
        const std::function<std::unique_ptr<TBase>()>* creator =
            foundCreator == _creators.end() ? nullptr : &foundCreator->second;

        if (creator == nullptr)
        {
            Report(creationData, "Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " +
                                     node.GetNameSpelling() + " element's type " + node.GetTypeSpelling() +
                                     " is not registered");
            return false;
        }

        const ComponentDescription& description = _descriptions.at(node.GetType());

        if (!description.RefuseUndescribed(creationData, false))
        {
            return false;
        }

        std::unique_ptr<TBase> created = (*creator)();

        if (created == nullptr)
        {
            // Port only: a creator that hands back null fails the C# with a NullReferenceException at Init. The C++
            // asserts and refuses the element without a report.
            GAIA_ASSERT(created != nullptr,
                        "The creator registered for " + node.GetTypeSpelling() + " made no component.");
            return false;
        }

        if (!created->Init(creationData))
        {
            Report(creationData, "Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " +
                                     node.GetNameSpelling() + " element's type " + node.GetTypeSpelling() +
                                     " failed to initialize");
            return false;
        }

        if (!description.RefuseShortSlots(creationData))
        {
            return false;
        }

        component = std::move(created);
        return true;
    }

    template <typename TBase>
    inline void ComponentFactory<TBase>::Report(const AiCreationData& creationData, std::string_view message)
    {
        creationData.ReportError(message);
    }
}
