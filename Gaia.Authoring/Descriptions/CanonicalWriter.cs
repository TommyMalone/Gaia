using System;
using System.Collections.Generic;
using System.Globalization;
using Gaia.Authoring.Documents;
using Gaia.Core.Factories;
using Gaia.Core.Spatial;
using Gaia.Core.Specifications;

namespace Gaia.Authoring.Descriptions
{
    /// <summary>
    ///     Writes a document as the text a save writes, in the spellings and attribute order a <see cref="FactorySet" />
    ///     gives each element it describes. When the value of an attribute a description names reads as its kind, it is
    ///     written in the one standard form for that kind, so <c>TRUE</c> and <c>True</c> are both saved as <c>true</c>.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         Each call copies the document's tree through the public members of its nodes and writes the copy through
    ///         <see cref="XmlSpecificationWriter" />, which lays the text out. The document is only read, so a write leaves
    ///         its tree as it was, records no undo step and does not change <see cref="AuthoringDocument.IsDirty" />. The set
    ///         is only read too, and nothing is kept between calls.
    ///     </para>
    ///     <para>
    ///         An element that <see cref="DescriptionResolver" /> resolves as <see cref="ResolutionKind.Described" /> is
    ///         copied under the spelling its <see cref="SlotDescription" /> gives its name, and the root under
    ///         <see cref="FactorySet.RootName" />. When its slot is of a <see cref="ConceptualAbstraction" />, its Type
    ///         attribute is copied in the spelling the factory's latest registration of that Type gave. No factory chooses the
    ///         root or an inline element by its Type attribute, so a Type attribute on either is copied as it stands in the
    ///         file, and the loader's refusal of it names the line it stands on. The attributes the element's
    ///         <see cref="ComponentDescription" /> names come first, in the description's order and spelling, and the
    ///         element's other attributes follow in the element's own order and spelling.
    ///     </para>
    ///     <para>
    ///         The writer reads the value of each attribute the description names with the <see cref="ValueParsing" />
    ///         function for the attribute's <see cref="AttributeKind" />. It is the function the node's reader for that kind
    ///         calls when a file is loaded, and it reports nothing, so the writer can try a value without logging an error. A
    ///         value that reads as its kind is written in the standard form for that kind. A boolean is written true or false.
    ///         An enumeration is written as the description spells the choice it matches. An integer is written as its number,
    ///         so +07 is written 7. A float is written in the fewest digits that read back as the same float, with no
    ///         exponent, and a negative zero is written 0. A vector or a rotation is written in parentheses, each part as a
    ///         float, with one space after each comma. A rotation keeps the three angles as authored, since a
    ///         <see cref="Rotation" /> built from them can give the same turn back as three other angles. A string, a variable
    ///         name, a value that does not read as its kind and the value of an attribute the description does not name are
    ///         written as they stand in the file.
    ///     </para>
    ///     <para>
    ///         An element of any other <see cref="ResolutionKind" /> is copied as it stands, since no description says how
    ///         to spell or order it. Its name, its Type and its attributes keep the spellings and the order they have in the
    ///         file, and each of its values is written as it stands in the file. For every element, the comments and the order
    ///         of the children are copied as they stand.
    ///     </para>
    /// </remarks>
    public static class CanonicalWriter
    {
        /// <summary>The text a save writes for the document, over the descriptions the set holds.</summary>
        public static string Write(AuthoringDocument document, FactorySet factories)
        {
            return Write(document, factories, out _);
        }

        /// <summary>
        ///     The text with the line each node opens on. The text is the one the overload taking no map returns, and the
        ///     nodes are the document's own.
        /// </summary>
        /// <remarks>
        ///     The copy holds one node for each of the document's, in the same order and with the same comments, and
        ///     <see cref="XmlSpecificationWriter" /> writes every attribute on its element's opening line. Each node is therefore
        ///     on the line <see cref="AuthoringDocument" /> writes it on.
        /// </remarks>
        /// <param name="document">The document whose tree is written, which is read and not changed.</param>
        /// <param name="factories">The set whose descriptions give each described element its spellings and attribute order.</param>
        /// <param name="lineByNode">
        ///     For every node of the document's tree, the line of the returned text its copy's opening tag is
        ///     on, counted from 1 as <see cref="SpecificationNode.LineNumber" /> is, which is the line a report names when the
        ///     text is read back.
        /// </param>
        public static string Write(
            AuthoringDocument document,
            FactorySet factories,
            out IReadOnlyDictionary<SpecificationNode, int> lineByNode)
        {
            Dictionary<SpecificationNode, SpecificationNode> nodeByCopy = new();
            SpecificationNode copy = Copy(factories, document.Root, nodeByCopy);
            XmlSpecificationWriter writer = new();
            string text = writer.Write(copy, out IReadOnlyDictionary<SpecificationNode, int> lineByCopy);
            Dictionary<SpecificationNode, int> lines = new();

            foreach (KeyValuePair<SpecificationNode, int> entry in lineByCopy)
            {
                lines[nodeByCopy[entry.Key]] = entry.Value;
            }

            lineByNode = lines;
            return text;
        }

        /// <summary>Copies a node and everything beneath it, recording each copy against the node it was made from.</summary>
        private static SpecificationNode Copy(
            FactorySet factories,
            SpecificationNode node,
            Dictionary<SpecificationNode, SpecificationNode> nodeByCopy)
        {
            Resolution resolution = DescriptionResolver.Resolve(factories, node);

            SpecificationNode copy = resolution.Kind == ResolutionKind.Described
                ? CopyDescribed(factories, node, resolution)
                : new SpecificationNode(node.NameSpelling, node.TypeSpelling);

            // The copy holds the attributes the description names, in its order, each value already in its standard
            // form. This loop adds the element's other attributes after them, as they stand in the file. It skips an
            // attribute the copy already holds, since setting it again would put the value from the file back over the
            // standard form.
            for (int index = 0; index < node.AttributeSpellings.Count; index++)
            {
                string spelling = node.AttributeSpellings[index];

                if (!copy.HasAttribute(spelling))
                {
                    node.TryGetString(spelling, out string value);
                    copy.SetAttribute(spelling, value);
                }
            }

            foreach (string comment in node.LeadingComments)
            {
                copy.AddLeadingComment(comment);
            }

            foreach (SpecificationNode child in node.Children)
            {
                copy.AddChild(Copy(factories, child, nodeByCopy));
            }

            foreach (string comment in node.TrailingComments)
            {
                copy.AddTrailingComment(comment);
            }

            nodeByCopy[copy] = node;
            return copy;
        }

        /// <summary>
        ///     Builds the copy of an element the resolver described, under the name and the Type it is written with. The copy
        ///     carries those of the element's attributes the description names, in the description's order and spelling, each
        ///     value in the text <see cref="ValueText" /> gives it.
        /// </summary>
        private static SpecificationNode CopyDescribed(
            FactorySet factories,
            SpecificationNode node,
            Resolution resolution)
        {
            SlotDescription? slot = resolution.Slot;
            ComponentDescription description = resolution.Description!;

            // The resolver gives a described element no slot when it is the root, which no parent's slot names.
            string name = slot == null ? FactorySet.RootName : slot.Spelling;
            SpecificationNode copy = new(name, TypeSpelling(factories, node, slot));

            for (int index = 0; index < description.Attributes.Count; index++)
            {
                AttributeDescription attribute = description.Attributes[index];

                if (node.TryGetString(attribute.Name, out string value))
                {
                    copy.SetAttribute(attribute.Spelling, ValueText(attribute, value));
                }
            }

            return copy;
        }

        /// <summary>The spelling a described element's Type is copied under.</summary>
        /// <remarks>
        ///     An element of a conceptual abstraction's slot takes the spelling the factory's latest registration of its Type
        ///     gave, which <see cref="IComponentFactory.TypeSpellings" /> holds at the Type's index in
        ///     <see cref="IComponentFactory.Types" />. The resolver found the element's description under that Type, and a factory
        ///     registers a Type's name and its description together, so the loop finds it. The root and an inline element are
        ///     chosen by no Type, so a Type attribute on either keeps the spelling it has in the file.
        /// </remarks>
        private static string TypeSpelling(FactorySet factories, SpecificationNode node, SlotDescription? slot)
        {
            ConceptualAbstraction? abstraction = slot?.Abstraction;

            if (abstraction != null)
            {
                IComponentFactory factory = factories.Factory(abstraction.Value);

                for (int index = 0; index < factory.Types.Count; index++)
                {
                    if (factory.Types[index] == node.Type)
                    {
                        return factory.TypeSpellings[index];
                    }
                }
            }

            return node.TypeSpelling;
        }

        /// <summary>The text the value of a described attribute is written as.</summary>
        /// <remarks>
        ///     The authored text is read by the <see cref="ValueParsing" /> function for the attribute's kind. A text the
        ///     function reads is written in the standard form for the kind, which the function reads back as the same value. Any
        ///     other text is written as it stands in the file.
        /// </remarks>
        private static string ValueText(AttributeDescription attribute, string authored)
        {
            switch (attribute.Kind)
            {
                case AttributeKind.Bool:
                    if (!ValueParsing.TryParseBool(authored, out bool isTrue))
                    {
                        return authored;
                    }

                    return isTrue ? "true" : "false";
                case AttributeKind.Int:
                    return ValueParsing.TryParseInt(authored, out int integer)
                        ? FormattableString.Invariant($"{integer}")
                        : authored;
                case AttributeKind.Float:
                    return ValueParsing.TryParseFloat(authored, out float number) ? FloatText(number) : authored;
                case AttributeKind.Vector2:
                    return ValueParsing.TryParseVector2(authored, out Vector2 pair)
                        ? $"({FloatText(pair.X)}, {FloatText(pair.Y)})"
                        : authored;
                case AttributeKind.Vector3:
                    return ValueParsing.TryParseVector3(authored, out Vector3 triple)
                        ? $"({FloatText(triple.X)}, {FloatText(triple.Y)}, {FloatText(triple.Z)})"
                        : authored;
                case AttributeKind.Rotation:
                    return ValueParsing.TryParseRotation(authored, out float pitch, out float yaw, out float roll)
                        ? $"({FloatText(pitch)}, {FloatText(yaw)}, {FloatText(roll)})"
                        : authored;
                case AttributeKind.Enumeration:
                    // An Enumeration described through Optional or Required has no choices, so no text matches one.
                    return attribute.Choices != null &&
                           ValueParsing.TryMatchChoice(authored, attribute.Choices, out string choice)
                        ? choice
                        : authored;
                default:
                    // A String or a VariableName is written as it stands in the file, since a space in it is part of
                    // what it names.
                    return authored;
            }
        }

        /// <summary>The shortest digits that read back as the float, with no exponent, and 0 for a negative zero.</summary>
        /// <remarks>
        ///     The digits are the runtime's shortest text for the float, which FormattableString.Invariant gives. The runtime
        ///     writes an exponent only when a float has more than nine digits before its point or its first digit more than four
        ///     places after it. It then writes one digit before the point, as in 1E+20 and 1.5E-07. Moving the point by the
        ///     exponent keeps the digits in their order. A positive exponent leaves zeros after them, and a negative one leaves 0,
        ///     the point and zeros before them.
        /// </remarks>
        private static string FloatText(float value)
        {
            // A negative zero is equal to zero, and the runtime writes it -0.
            if (value == 0f)
            {
                return "0";
            }

            string shortest = FormattableString.Invariant($"{value}");
            string[] parts = shortest.Split('E');

            if (parts.Length == 1)
            {
                return shortest;
            }

            string sign = parts[0][0] == '-' ? "-" : string.Empty;
            string digits = parts[0].Substring(sign.Length).Replace(".", string.Empty);
            int exponent = int.Parse(parts[1], NumberStyles.AllowLeadingSign, CultureInfo.InvariantCulture);

            return exponent > 0
                ? sign + digits + new string('0', exponent + 1 - digits.Length)
                : sign + "0." + new string('0', -exponent - 1) + digits;
        }
    }
}
