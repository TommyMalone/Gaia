using System;
using System.Collections.Generic;
using System.Globalization;
using Gaia.Core.Spatial;

namespace Gaia.Core.Specifications
{
    /// <summary>Reads the text of a value as its kind, reporting nothing.</summary>
    /// <remarks>
    ///     Each function answers whether the text reads as its kind and hands back the value when it does. When it does
    ///     not, the value is the type's default, and a choice is the empty text. The readers of
    ///     <see cref="SpecificationNode" /> call the function for their kind and report the text when it answers no, so what a
    ///     reader accepts is what its function accepts.
    /// </remarks>
    public static class ValueParsing
    {
        /// <summary>Whether the text is true or false in any casing.</summary>
        public static bool TryParseBool(string text, out bool value)
        {
            // An attribute's name matches in any casing, so its value is taken in any casing as well, and the chapter's
            // Veto="True" reads as true.
            if (string.Equals(text, "true", StringComparison.OrdinalIgnoreCase))
            {
                value = true;
                return true;
            }

            if (string.Equals(text, "false", StringComparison.OrdinalIgnoreCase))
            {
                value = false;
                return true;
            }

            value = default;
            return false;
        }

        /// <summary>Whether the text is a whole number in the invariant culture.</summary>
        public static bool TryParseInt(string text, out int value)
        {
            return int.TryParse(text, NumberStyles.Integer, CultureInfo.InvariantCulture, out value);
        }

        /// <summary>Whether the text is a number in the invariant culture, so a decimal mark is always a point.</summary>
        public static bool TryParseFloat(string text, out float value)
        {
            return float.TryParse(text, NumberStyles.Float, CultureInfo.InvariantCulture, out value);
        }

        /// <summary>Whether the text is two parts in parentheses, each a number, as in "(0, 1.5)".</summary>
        public static bool TryParseVector2(string text, out Vector2 value)
        {
            float[] parts = new float[2];

            if (TryParseTuple(text, parts))
            {
                value = new Vector2(parts[0], parts[1]);
                return true;
            }

            value = default;
            return false;
        }

        /// <summary>Whether the text is three parts in parentheses, each a number, as in "(0, 1.5, 300)".</summary>
        public static bool TryParseVector3(string text, out Vector3 value)
        {
            float[] parts = new float[3];

            if (TryParseTuple(text, parts))
            {
                value = new Vector3(parts[0], parts[1], parts[2]);
                return true;
            }

            value = default;
            return false;
        }

        /// <summary>
        ///     Whether the text is three angles in parentheses, handed back as typed. The angles are pitch, yaw and roll in
        ///     degrees, as in "(0, 45, 0)".
        /// </summary>
        /// <remarks>
        ///     The angles come back in the text's order, which is the order <see cref="Rotation.FromEulerAngles" /> takes
        ///     them. Each is the number the text holds. A rotation built from the three need not give the same three back, since
        ///     <see cref="Rotation.ToEulerAngles" /> can report the same turn as three other angles.
        /// </remarks>
        public static bool TryParseRotation(string text, out float pitch, out float yaw, out float roll)
        {
            float[] parts = new float[3];

            if (TryParseTuple(text, parts))
            {
                pitch = parts[0];
                yaw = parts[1];
                roll = parts[2];
                return true;
            }

            pitch = default;
            yaw = default;
            roll = default;
            return false;
        }

        /// <summary>Whether the text is one of the choices in any casing, and which.</summary>
        /// <remarks>
        ///     Only a whole choice matches, so a text holding a choice with spaces around it, two choices joined by a comma,
        ///     or the opening letters of a choice matches none. The choice handed back is spelled as the list spells it, and it is
        ///     the first in the list's order that matches.
        /// </remarks>
        public static bool TryMatchChoice(string text, IReadOnlyList<string> choices, out string choice)
        {
            for (int index = 0; index < choices.Count; index++)
            {
                if (string.Equals(text, choices[index], StringComparison.OrdinalIgnoreCase))
                {
                    choice = choices[index];
                    return true;
                }
            }

            choice = string.Empty;
            return false;
        }

        /// <summary>Whether the text is the tuple form in parentheses, read into as many numbers as parts has room for.</summary>
        /// <remarks>
        ///     Whitespace is allowed around the parentheses and around each part, and each part is read as TryParseFloat
        ///     reads a number. Anything else is refused, a different count of parts included.
        /// </remarks>
        private static bool TryParseTuple(string text, float[] parts)
        {
            string trimmed = text.Trim();

            if (trimmed.Length >= 2 && trimmed[0] == '(' && trimmed[trimmed.Length - 1] == ')')
            {
                string[] texts = trimmed.Substring(1, trimmed.Length - 2).Split(',');

                if (texts.Length == parts.Length)
                {
                    int parsed = 0;

                    while (parsed < parts.Length && TryParseFloat(texts[parsed], out parts[parsed]))
                    {
                        parsed++;
                    }

                    if (parsed == parts.Length)
                    {
                        return true;
                    }
                }
            }

            return false;
        }
    }
}
