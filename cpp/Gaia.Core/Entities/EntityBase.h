#pragma once

#include "DataStores/DataStoreBase.h"
#include "Spatial/Rotation.h"
#include "Spatial/Vector3.h"
#include "Strings/AiString.h"

namespace Gaia::Core::Entities
{
    /// <summary>Something in the world that the AI can reason about.</summary>
    /// <remarks>
    ///     The game writes Name, Position, Rotation, Scale and IsValid from outside this library, so their setters are
    ///     public.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.4.3</seealso>
    class EntityBase : public DataStores::DataStoreBase
    {
    protected:
        // Port only: the protected constructor, which keeps the class abstract as C# declares it.
        EntityBase();

    public:
        /// <summary>What this entity is called, for configuration and debug output.</summary>
        Strings::AiString GetName() const;

        void SetName(Strings::AiString value);

        /// <summary>Where this entity is.</summary>
        Spatial::Vector3 GetPosition() const;

        void SetPosition(Spatial::Vector3 value);

        /// <summary>
        ///     Which way this entity faces in the world, written by the game. The identity faces the world's forward, along
        ///     Z, and an entity whose facing the game never writes reports the identity, so a reader treats the two alike.
        /// </summary>
        /// <remarks>
        ///     <para>
        ///         The game writes the facing of the entity's root, a character's body rather than its head or its aim, as
        ///         resolved through whatever hierarchy the game places it under.
        ///     </para>
        ///     <para>
        ///         An actor's facing is the game's own. A contact's is the one its believer last saw, which may differ from the
        ///         actor's as its other values may. A threat's is its own when the game writes one, and the identity when it has
        ///         none, such as an explosion.
        ///     </para>
        /// </remarks>
        Spatial::Rotation GetRotation() const;

        void SetRotation(Spatial::Rotation value);

        /// <summary>
        ///     How this entity is stretched in the world along its own right, up and forward, written by the game, and (1, 1,
        ///     1) until written, which is its authored size.
        /// </summary>
        /// <remarks>
        ///     It is the scale in the world, resolved through whatever hierarchy the game places the entity under, as
        ///     Rotation is. Three numbers hold a world scale exactly unless an ancestor is scaled unevenly in the plane the entity
        ///     is turned in, which skews the shape. Then no three numbers hold it, and the game hands over its engine's nearest
        ///     fit. It follows Rotation's rules for each kind of entity, the game's value on an actor, the last seen on a contact,
        ///     and (1, 1, 1) on a threat with none.
        /// </remarks>
        Spatial::Vector3 GetScale() const;

        void SetScale(Spatial::Vector3 value);

        /// <summary>False once the entity no longer represents anything the AI should act on.</summary>
        bool IsValid() const;

        void SetIsValid(bool value);

    private:
        // Backing fields of the auto-properties above.
        Strings::AiString _name = Strings::AiString::Empty;
        Spatial::Vector3 _position;
        Spatial::Rotation _rotation = Spatial::Rotation::Identity;
        Spatial::Vector3 _scale = Spatial::Vector3(1.0f, 1.0f, 1.0f);
        bool _isValid = true;
    };
}
