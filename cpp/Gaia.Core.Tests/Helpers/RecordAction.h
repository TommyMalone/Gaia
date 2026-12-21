#pragma once

#include <string>
#include <string_view>
#include <vector>

#include <Actions/ActionBase.h>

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
        // Not in the pilot: Builder, a description for loading from a file.

        // Not in the pilot: DoneAttribute, a description for loading from a file.

    public:
        // Not in the pilot: Description, a description for loading from a file.

    private:
        std::vector<std::string>& _log;
        bool _isDone;

    public:
        // Internal to the library.
        /// <summary>
        ///     Creates an action a spec registers on a <see cref="FactorySet" /> for loading to build by type name, appending
        ///     to the given log under its loaded Name.
        /// </summary>
        /// <param name="log">The shared list every lifecycle call is appended to. The spec owns it and reads it back.</param>
        explicit RecordAction(std::vector<std::string>& log);

        // Internal to the library.
        /// <summary>Creates an action that appends to the given log under the given name.</summary>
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
        // Not in the pilot: OnInit, which reads the Done attribute from a file.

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
