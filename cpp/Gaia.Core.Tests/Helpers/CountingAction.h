#pragma once

// Port only: this file has no C# twin. RecordAction builds a string for every lifecycle call it records, so a spec that
// measures allocation runs this instead, which counts the calls in plain integers.

#include <string_view>

#include <Actions/ActionBase.h>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>An action that counts the lifecycle calls it receives, allocating nothing.</summary>
    class CountingAction final : public Actions::ActionBase
    {
    public:
        /// <summary>Creates an action that is never done.</summary>
        CountingAction();

        /// <summary>Always false, so the option keeps running.</summary>
        bool IsDone() const override;

        /// <summary>How many times Select has reached the action.</summary>
        int GetSelectCount() const;

        /// <summary>How many times Update has reached the action.</summary>
        int GetUpdateCount() const;

        /// <summary>How many times Deselect has reached the action.</summary>
        int GetDeselectCount() const;

    protected:
        /// <summary>Counts the call.</summary>
        void OnSelect() override;

        /// <summary>Counts the call.</summary>
        void OnDeselect() override;

        /// <summary>Counts the call.</summary>
        void OnUpdate() override;

    private:
        int _selectCount = 0;
        int _updateCount = 0;
        int _deselectCount = 0;

    public:
        // Port only: GetTypeName, the class's own name, since it has no C# type, which a message that prints
        // GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
