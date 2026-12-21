#pragma once

#include <string>
#include <string_view>
#include <unordered_map>

#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Specifications
{
    /// <summary>Writes a specification node tree back out as XML text in a canonical format.</summary>
    /// <remarks>
    ///     <para>
    ///         Every tree is written in one fixed layout, whether its file was first written by hand or by a tool, so a diff
    ///         between two written versions of a file shows only the lines whose content changed. Elements indent by four
    ///         spaces per level, Type is always the first attribute and is always written as Type, the remaining attributes
    ///         keep the order they were set in, an element without children or trailing comments closes itself, and every line
    ///         ends with a line feed alone, so a version control system that normalizes line endings converts them for each
    ///         platform.
    ///     </para>
    ///     <para>
    ///         The element's name, the attributes' names and the Type's value are written in the spelling the node keeps, so
    ///         the text is a function of the tree, and two documents that spell one name differently each write their own
    ///         spelling in one process.
    ///     </para>
    ///     <para>
    ///         A hand-commented file already in the canonical form survives a round trip through
    ///         <see cref="XmlSpecificationReader" /> and this writer byte for byte, its comments included.
    ///     </para>
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.6.3</seealso>
    class XmlSpecificationWriter final
    {
    private:
        static constexpr std::string_view Indent = "    ";

    public:
        /// <summary>Writes the tree rooted at the given node as canonical XML text, ending with a newline.</summary>
        std::string Write(const SpecificationNode& root) const;

        /// <summary>Writes the tree as the overload taking the root alone does, and reports where each node was written.</summary>
        /// <param name="root">The node the written document's root element describes.</param>
        /// <param name="lineByNode">
        ///     For every node of the tree, the line of the returned text its opening tag is on, counted from
        ///     1 as <see cref="SpecificationNode.GetLineNumber" /> is, which is the line a report names when the text is read back.
        /// </param>
        /// <remarks>Port: the map is keyed by each node's address, which stays the node's for as long as the tree holds it.</remarks>
        std::string Write(const SpecificationNode& root,
                          std::unordered_map<const SpecificationNode*, int>& lineByNode) const;

    private:
        /// <summary>Writes one node at the given depth, and its children one level deeper.</summary>
        /// <param name="builder">The text written so far.</param>
        /// <param name="node">The node to write.</param>
        /// <param name="depth">How many levels the node is indented by.</param>
        /// <param name="lineByNode">Where each node's line is recorded, or null when the caller did not ask for the lines.</param>
        /// <param name="lineCount">How many line feeds the builder holds, incremented with each one appended.</param>
        static void WriteNode(std::string& builder, const SpecificationNode& node, int depth,
                              std::unordered_map<const SpecificationNode*, int>* lineByNode, int& lineCount);

        /// <summary>Writes one comment at the given depth, its text exactly as the node holds it, and ends the line after it.</summary>
        /// <remarks>A comment may hold line feeds of its own, which are counted so the lines reported below it stay right.</remarks>
        static void AppendComment(std::string& builder, std::string_view comment, int depth, int& lineCount);

        static void AppendIndent(std::string& builder, int depth);

        /// <summary>Writes an attribute's text so that the reader gives back exactly what the node holds.</summary>
        /// <remarks>
        ///     The characters XML reserves are written as entities. A tab, a line feed and a carriage return are written as
        ///     character references, because a parser turns each of them into a space when it stands in an attribute as itself.
        /// </remarks>
        static void AppendEscaped(std::string& builder, std::string_view text);
    };
}
