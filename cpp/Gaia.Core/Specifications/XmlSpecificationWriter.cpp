#include "Specifications/XmlSpecificationWriter.h"

#include <cstddef>
#include <memory>
#include <utility>

namespace Gaia::Core::Specifications
{
    std::string XmlSpecificationWriter::Write(const SpecificationNode& root) const
    {
        std::string builder;
        int lineCount = 0;
        WriteNode(builder, root, 0, nullptr, lineCount);
        return builder;
    }

    std::string XmlSpecificationWriter::Write(const SpecificationNode& root,
                                              std::unordered_map<const SpecificationNode*, int>& lineByNode) const
    {
        std::string builder;
        std::unordered_map<const SpecificationNode*, int> lines;
        int lineCount = 0;
        WriteNode(builder, root, 0, &lines, lineCount);
        lineByNode = std::move(lines);
        return builder;
    }

    void XmlSpecificationWriter::WriteNode(std::string& builder, const SpecificationNode& node, int depth,
                                           std::unordered_map<const SpecificationNode*, int>* lineByNode,
                                           int& lineCount)
    {
        for (const std::string& comment : node.GetLeadingComments())
        {
            AppendComment(builder, comment, depth, lineCount);
        }

        if (lineByNode != nullptr)
        {
            (*lineByNode)[&node] = lineCount + 1;
        }

        AppendIndent(builder, depth);
        builder.append(1, '<').append(node.GetNameSpelling());

        if (node.GetTypeSpelling().length() > 0)
        {
            builder.append(" Type=\"");
            AppendEscaped(builder, node.GetTypeSpelling());
            builder.append(1, '"');
        }

        for (int index = 0; index < static_cast<int>(node.GetAttributeSpellings().size()); index++)
        {
            builder.append(1, ' ').append(node.GetAttributeSpellings()[static_cast<std::size_t>(index)]).append("=\"");
            AppendEscaped(builder, node.AttributeTextAt(index));
            builder.append(1, '"');
        }

        if (node.GetChildren().size() == 0 && node.GetTrailingComments().size() == 0)
        {
            builder.append("/>\n");
            lineCount++;
            return;
        }

        builder.append(">\n");
        lineCount++;

        for (const std::shared_ptr<SpecificationNode>& child : node.GetChildren())
        {
            WriteNode(builder, *child, depth + 1, lineByNode, lineCount);
        }

        for (const std::string& comment : node.GetTrailingComments())
        {
            AppendComment(builder, comment, depth + 1, lineCount);
        }

        AppendIndent(builder, depth);
        builder.append("</").append(node.GetNameSpelling()).append(">\n");
        lineCount++;
    }

    void XmlSpecificationWriter::AppendComment(std::string& builder, std::string_view comment, int depth,
                                               int& lineCount)
    {
        AppendIndent(builder, depth);
        builder.append("<!--").append(comment).append("-->\n");
        lineCount++;

        for (char character : comment)
        {
            if (character == '\n')
            {
                lineCount++;
            }
        }
    }

    void XmlSpecificationWriter::AppendIndent(std::string& builder, int depth)
    {
        for (int level = 0; level < depth; level++)
        {
            builder.append(Indent);
        }
    }

    void XmlSpecificationWriter::AppendEscaped(std::string& builder, std::string_view text)
    {
        // Port: the text is UTF-8, and every byte the cases below do not name is copied as it stands, since none of them
        // is part of a longer character's bytes.
        for (char character : text)
        {
            switch (character)
            {
            case '&':
                builder.append("&amp;");
                break;
            case '<':
                builder.append("&lt;");
                break;
            case '>':
                builder.append("&gt;");
                break;
            case '"':
                builder.append("&quot;");
                break;
            case '\t':
                builder.append("&#x9;");
                break;
            case '\n':
                builder.append("&#xA;");
                break;
            case '\r':
                builder.append("&#xD;");
                break;
            default:
                builder.append(1, character);
                break;
            }
        }
    }
}
