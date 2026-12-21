#pragma once

#include <string>
#include <string_view>
#include <vector>

#include <Actions/ActionBase.h>
#include <Factories/AttributeDescription.h>
#include <Factories/ComponentDescription.h>
#include <Factories/DescriptionBuilder.h>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>
    ///     An action that records every lifecycle call it receives as "Name.Phase". Stands in for a game's own actions,
    ///     such as Move or FireWeapon. Recording Select, Deselect, and Update separately is what lets a spec distinguish an
    ///     option that kept running from one that was torn down and restarted.
    /// </summary>
    /// <remarks>Specs that compare whole logs write the expected entries grouped a cycle per line.</remarks>
    class RecordAction final : public Actions::ActionBase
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
        // Internal to the library.
        /// <summary>Describes the action for a spec that registers it, the Name every action reads and the optional Done.</summary>
        static const Factories::ComponentDescription& Description();

    private:
        std::vector<std::string>& _log;
        bool _isDone;

    public:
        // Internal to the library.
        /// <summary>
        ///     Creates an action a spec registers on a <see cref="FactorySet" /> for loading to build by type name, appending
        ///     to the given log under its loaded Name.
        /// </summary>
        /// <remarks>Port: the spec owns the list, and keeps it alive longer than the action.</remarks>
        /// <param name="log">The shared list every lifecycle call is appended to. The spec owns it and reads it back.</param>
        explicit RecordAction(std::vector<std::string>& log);

        // Internal to the library.
        /// <summary>Creates an action that appends to the given log under the given name.</summary>
        /// <remarks>Port: the spec owns the list, and keeps it alive longer than the action.</remarks>
        /// <param name="name">The prefix each recorded entry is written with, as name.Phase.</param>
        /// <param name="log">The shared list every lifecycle call is appended to. The spec owns it and reads it back.</param>
        /// <param name="isDone">
        ///     The initial IsDone. Defaults to true, so the option is done as soon as it is selected. Pass false
        ///     for an action that keeps its option running until SetDone is called.
        /// </param>
        RecordAction(std::string_view name, std::vector<std::string>& log, bool isDone = true);

        /// <summary>Whatever the constructor, a loaded Done attribute or SetDone last set.</summary>
        bool IsDone() const override;

    protected:
        /// <summary>Takes an optional Done attribute for actions that keep running.</summary>
        bool OnInit(Factories::AiCreationData& creationData) override;

        /// <summary>Records "Name.Select".</summary>
        void OnSelect() override;

        /// <summary>Records "Name.Deselect".</summary>
        void OnDeselect() override;

        /// <summary>Records "Name.Update".</summary>
        void OnUpdate() override;

    public:
        // Internal to the library.
        /// <summary>Replaces the done flag from here on.</summary>
        void SetDone(bool isDone);

    private:
        /// <summary>Appends the entry for the given phase to the log, as "Name.Phase".</summary>
        void Record(std::string_view phase);

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
