#include "Entities/Actor.h"

#include "Brains/Brain.h"

namespace Gaia::Core::Entities
{
    Actor::Actor() = default;

    Brains::Brain* Actor::GetBrain() const
    {
        return _brain;
    }

    void Actor::SetBrain(Brains::Brain* value)
    {
        _brain = value;
    }

    void Actor::Update()
    {
        if (GetBrain() != nullptr)
        {
            GetBrain()->Update();
        }
    }
}
