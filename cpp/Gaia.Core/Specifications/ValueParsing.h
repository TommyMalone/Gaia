#pragma once

#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "Spatial/Vector2.h"
#include "Spatial/Vector3.h"

namespace Gaia::Core::Specifications
{
    /// <summary>Reads the text of a value as its kind, reporting nothing.</summary>
    /// <remarks>
    ///     Each function answers whether the text reads as its kind and hands back the value when it does. When it does
    ///     not, the value is the type's default, and a choice is the empty text. The readers of
    ///     <see cref="SpecificationNode" /> call the function for their kind and report the text when it answers no, so what a
    ///     reader accepts is what its function accepts.
    /// </remarks>
    class ValueParsing
    {
    public:
        // Port only: the deleted constructor, which keeps the class static as C# declares it.
        ValueParsing() = delete;

        /// <summary>Whether the text is true or false in any casing.</summary>
        static bool TryParseBool(std::string_view text, bool& value);

        /// <summary>Whether the text is a whole number in the invariant culture.</summary>
        static bool TryParseInt(std::string_view text, int& value);

        /// <summary>Whether the text is a number in the invariant culture, so a decimal mark is always a point.</summary>
        static bool TryParseFloat(std::string_view text, float& value);

        /// <summary>Whether the text is two parts in parentheses, each a number, as in "(0, 1.5)".</summary>
        static bool TryParseVector2(std::string_view text, Spatial::Vector2& value);

        /// <summary>Whether the text is three parts in parentheses, each a number, as in "(0, 1.5, 300)".</summary>
        static bool TryParseVector3(std::string_view text, Spatial::Vector3& value);

        /// <summary>
        ///     Whether the text is three angles in parentheses, handed back as typed. The angles are pitch, yaw and roll in
        ///     degrees, as in "(0, 45, 0)".
        /// </summary>
        /// <remarks>
        ///     The angles come back in the text's order, which is the order <see cref="Rotation.FromEulerAngles" /> takes
        ///     them. Each is the number the text holds. A rotation built from the three need not give the same three back, since
        ///     <see cref="Rotation.ToEulerAngles" /> can report the same turn as three other angles.
        /// </remarks>
        static bool TryParseRotation(std::string_view text, float& pitch, float& yaw, float& roll);

        /// <summary>Whether the text is one of the choices in any casing, and which.</summary>
        /// <remarks>
        ///     Only a whole choice matches, so a text holding a choice with spaces around it, two choices joined by a comma,
        ///     or the opening letters of a choice matches none. The choice handed back is spelled as the list spells it, and it is
        ///     the first in the list's order that matches.
        ///     Port: the choice handed back views the list's own text, as the C# hands back the list's string, so reading
        ///     an enumeration allocates nothing.
        /// </remarks>
        static bool TryMatchChoice(std::string_view text, const std::vector<std::string>& choices,
                                   std::string_view& choice);

    private:
        /// <summary>Whether the text is the tuple form in parentheses, read into as many numbers as parts has room for.</summary>
        /// <remarks>
        ///     Whitespace is allowed around the parentheses and around each part, and each part is read as TryParseFloat
        ///     reads a number. Anything else is refused, a different count of parts included.
        /// </remarks>
        static bool TryParseTuple(std::string_view text, std::span<float> parts);
    };
}
