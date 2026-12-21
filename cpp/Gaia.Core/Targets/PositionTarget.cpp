#include "Targets/PositionTarget.h"

namespace Gaia::Core::Targets
{
    using Spatial::Vector3;

    Vector3 PositionTarget::GetPosition() const
    {
        return _position;
    }

    void PositionTarget::SetPosition(Vector3 value)
    {
        _position = value;
    }

    // Pending loading: OnInit.

    bool PositionTarget::TryGetPosition(Vector3& position)
    {
        position = GetPosition();

        return true;
    }

    std::string_view PositionTarget::GetTypeName() const
    {
        return "PositionTarget";
    }
}
