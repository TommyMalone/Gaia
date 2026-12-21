#pragma once

#include <string>
#include <vector>

#include <Actions/ActionBase.h>
#include <Factories/AttributeDescription.h>
#include <Factories/ComponentDescription.h>
#include <Factories/DescriptionBuilder.h>
#include <Strings/AiString.h>

namespace Gaia::Core::HostSpecs
{
    /// <summary>A game-defined action built against the public surface alone, recording each selection it receives.</summary>
    /// <remarks>
    ///     The names script checks that this type calls no library member a C# host could not reach, so the ActionBase
    ///     hooks, the creation data, the node accessors, the <see cref="DescriptionBuilder" /> and
    ///     <see cref="ActionBase.NameAttribute" /> this type reaches are the surface a host gets.
    /// </remarks>
    // Port: the members the C# makes internal to the host spec project are public, since C++ has no assembly to keep
    // them in, and none of them is the library's.
    class HostRecordAction final : public Actions::ActionBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& Builder();

        /// <summary>Describes the optional Done attribute OnInit reads by.</summary>
        static const Factories::AttributeDescription& DoneAttribute();

    public:
        /// <summary>Describes the action for the host specs that register it.</summary>
        static const Factories::ComponentDescription& Description();

    private:
        std::vector<std::string>& _selections;

        bool _isDone = true;

    public:
        /// <summary>Creates an action for the factories to build, appending each selection to the given list.</summary>
        /// <remarks>Port: the host owns the list, and keeps it alive longer than the action.</remarks>
        explicit HostRecordAction(std::vector<std::string>& selections);

        /// <summary>Creates a named action for hand assembly, appending each selection to the given list.</summary>
        /// <remarks>Port: the host owns the list, and keeps it alive longer than the action.</remarks>
        HostRecordAction(Strings::AiString name, std::vector<std::string>& selections);

        /// <inheritdoc />
        bool IsDone() const override;

    protected:
        /// <summary>Takes an optional Done attribute, so a configuration can mark an action that keeps running.</summary>
        bool OnInit(Factories::AiCreationData& creationData) override;

        /// <summary>Records the action's name.</summary>
        void OnSelect() override;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
