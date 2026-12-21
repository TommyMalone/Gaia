#pragma once

#include <string_view>

#include "Spatial/Vector3.h"
#include "Targets/TargetBase.h"

namespace Gaia::Core::Targets
{
    /// <summary>A fixed position, written into the configuration or set by the host.</summary>
    /// <remarks><see cref="TargetBase.HasEntity" /> is always false and <see cref="TargetBase.IsValid" /> is always true.</remarks>
    /// <seealso>"Modular AI", Section 8.5.5</seealso>
    class PositionTarget final : public TargetBase
    {
    private:
        // Pending loading: Builder.

        // Pending loading: PositionAttribute.

    public:
        // Pending loading: Description.

        /// <summary>Where this target is.</summary>
        Spatial::Vector3 GetPosition() const;

        /// <summary>Where this target is.</summary>
        void SetPosition(Spatial::Vector3 value);

        // Pending loading: OnInit.

        /// <inheritdoc />
        bool TryGetPosition(Spatial::Vector3& position) override;

    private:
        // Backing field of the auto-property above.
        Spatial::Vector3 _position;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}
