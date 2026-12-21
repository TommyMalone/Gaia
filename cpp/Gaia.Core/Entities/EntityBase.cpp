#include "Entities/EntityBase.h"

namespace Gaia::Core::Entities
{
    EntityBase::EntityBase() = default;

    Strings::AiString EntityBase::GetName() const
    {
        return _name;
    }

    void EntityBase::SetName(Strings::AiString value)
    {
        _name = value;
    }

    Spatial::Vector3 EntityBase::GetPosition() const
    {
        return _position;
    }

    void EntityBase::SetPosition(Spatial::Vector3 value)
    {
        _position = value;
    }

    Spatial::Rotation EntityBase::GetRotation() const
    {
        return _rotation;
    }

    void EntityBase::SetRotation(Spatial::Rotation value)
    {
        _rotation = value;
    }

    Spatial::Vector3 EntityBase::GetScale() const
    {
        return _scale;
    }

    void EntityBase::SetScale(Spatial::Vector3 value)
    {
        _scale = value;
    }

    bool EntityBase::IsValid() const
    {
        return _isValid;
    }

    void EntityBase::SetIsValid(bool value)
    {
        _isValid = value;
    }
}
