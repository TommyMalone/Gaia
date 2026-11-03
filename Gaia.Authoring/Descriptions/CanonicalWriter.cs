using System.Collections.Generic;
using Gaia.Authoring.Documents;
using Gaia.Core.Factories;
using Gaia.Core.Specifications;

namespace Gaia.Authoring.Descriptions
{
    /// <summary>
    ///     Writes a document as the text a save writes, in the spellings and attribute order a <see cref="FactorySet" />
    ///     gives each element it describes.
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
    ///         An element of any other <see cref="ResolutionKind" /> is copied as it stands, since no description says how
    ///         to spell or order it. Its name, its Type and its attributes keep the spellings and the order they have in the
    ///         file. For every element, each attribute's value is copied as typed, and the comments and the order of the
    ///         children as they stand.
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

            // A described element's copy now carries every attribute of the element its description names, and any
            // other element's copy carries none. An attribute the copy lacks is therefore one the description does not
            // name, or any attribute of an element with no description.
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
        ///     carries those of the element's attributes the description names, in the description's order and spelling.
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
                    copy.SetAttribute(attribute.Spelling, value);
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
    }
}
