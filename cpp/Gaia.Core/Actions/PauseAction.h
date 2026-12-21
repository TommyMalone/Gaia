#pragma once

#include <string_view>

#include "Actions/ActionBase.h"
#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Services/Time/ITimeSource.h"
#include "Services/Time/Seconds.h"
#include "Services/Time/SystemTimeSource.h"

namespace Gaia::Core::Actions
{
    /// <summary>An action that reports that it is done once its Duration has passed.</summary>
    /// <seealso>"Modular AI", Section 8.5.4</seealso>
    class PauseAction final : public ActionBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::AttributeDescription& DurationAttribute();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

    private:
        /// <summary>True while the action is selected.</summary>
        bool _isRunning = false;

        /// <summary>The time the action was selected, which Duration is measured from.</summary>
        Services::Time::Seconds _startTime;

        // Port only: the source TimeSource starts at, which the C# makes with new. The action owns it.
        Services::Time::SystemTimeSource _defaultTimeSource;

    public:
        // Internal to the library.
        /// <summary>Creates a pause of no duration, so that it is done immediately until a configuration loads.</summary>
        PauseAction();

        // Internal to the library.
        /// <summary>Creates a pause of the given duration.</summary>
        /// <param name="duration">How long the action waits before reporting that it is done.</param>
        explicit PauseAction(Services::Time::Seconds duration);

        /// <summary>How long the action waits before reporting that it is done.</summary>
        Services::Time::Seconds GetDuration() const;

        // Internal to the library.
        /// <summary>How long the action waits before reporting that it is done.</summary>
        void SetDuration(Services::Time::Seconds value);

        /// <summary>Where the action reads the current time from.</summary>
        Services::Time::ITimeSource& GetTimeSource() const;

        // Internal to the library.
        /// <summary>Where the action reads the current time from.</summary>
        /// <remarks>
        ///     Port: the source is the game's, which it keeps alive longer than the action, or the one Init sets from the
        ///     creation data, whose default lives while a copy of that creation data, or the brain loaded with it, lives.
        /// </remarks>
        void SetTimeSource(Services::Time::ITimeSource& value);

        /// <summary>True once Duration has passed since the action was selected, or while the action is not selected.</summary>
        bool IsDone() const override;

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

        /// <inheritdoc />
        void OnSelect() override;

        /// <inheritdoc />
        void OnDeselect() override;

    private:
        // Backing fields of the auto-properties above.
        Services::Time::Seconds _duration;
        Services::Time::ITimeSource* _timeSource = &_defaultTimeSource;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
