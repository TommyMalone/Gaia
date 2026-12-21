#include "Entities/Threat.h"

namespace Gaia::Core::Entities
{
    EntityBase* Threat::GetSource() const
    {
        return _source;
    }

    void Threat::SetSource(EntityBase* value)
    {
        _source = value;
    }

    bool Threat::HasValidSource() const
    {
        return GetSource() != nullptr && GetSource()->IsValid();
    }
}
