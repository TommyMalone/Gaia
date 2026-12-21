#pragma once

#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "Services/Log/ILogSink.h"
#include "Services/Log/TraceLogSink.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Specifications
{
    /// <summary>
    ///     Builds <see cref="SpecificationNode" /> trees from XML text, the one place in the library that reads a
    ///     concrete format.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         The Type attribute is taken in any casing, as every other name is matched. Comments become the
    ///         <see cref="SpecificationNode.GetLeadingComments" /> of the element each stands above, or the
    ///         <see cref="SpecificationNode.GetTrailingComments" /> of the element it stands inside when no element follows it,
    ///         except a comment after the root's closing tag, which has no element to attach to and is reported as a warning.
    ///         Non whitespace text inside an element is reported as a warning naming the element, since a configuration is
    ///         attribute shaped and stray text usually indicates a mistake, but it does not fail the read.
    ///     </para>
    ///     <para>
    ///         The reader takes text rather than a file, so whatever owns files does its own reading and passes the name it
    ///         wants errors filed under. Text that is not well formed XML is reported as one error through
    ///         <see cref="GetLogSink" /> and yields no tree rather than an exception. A document that declares a document type is
    ///         refused as well, at the declaration's line, since a definition can declare an attribute default the text never
    ///         writes.
    ///     </para>
    ///     <para>
    ///         A well formed document can still describe a tree a node refuses to hold, and the reader reports each refusal
    ///         it meets as an error and reads on, the children of a refused element included. An element that carries Type or
    ///         any other name in two casings is refused, since a node matches names in any casing, and an element refused for
    ///         a namespace, for its name or for a second Type has its other attributes left unread, so a name among them
    ///         carried twice is reported by the read after that refusal is fixed. A namespace declaration, an element in a
    ///         namespace other than the default one, and an attribute in a namespace are refused, because Gaia reads no XML
    ///         namespace and dropping the prefix would take one name for another.
    ///     </para>
    ///     <para>
    ///         Port: the text is UTF-8 with no byte order mark, where the C# takes text already decoded, so a host reading
    ///         a file strips the mark, as File.ReadAllText does. Bytes that are not well formed UTF-8, the C++ form of an
    ///         unpaired surrogate, refuse the document as an invalid character, as .NET refuses the surrogate; a host that
    ///         wants the C#'s reading of a file with such bytes, one U+FFFD for each, replaces them before the read. The
    ///         parser is pugixml, vendored under cpp/third_party and included by this class's source file alone. Where .NET's
    ///         parser refuses a document pugixml takes, the source file refuses it too, at the line .NET names. A report
    ///         keeps Gaia's words and gives pugixml's description, or the port's own, where .NET's sentence stands in the C#.
    ///         A reader keeps the state of the read it is making, so one reader serves one thread at a time.
    ///     </para>
    /// </remarks>
    /// <seealso>Kevin Dill, "Six Factory System Tricks for Extensibility and Library Reuse", Game AI Pro 3, CRC Press, 2017</seealso>
    class XmlSpecificationReader final
    {
    public:
        /// <summary>Creates a reader reporting to the given sink, or to a <see cref="TraceLogSink" /> when given none.</summary>
        /// <remarks>Port: the game owns the sink, and keeps it alive for as long as the reader or a node it built may report.</remarks>
        explicit XmlSpecificationReader(Services::Log::ILogSink& logSink);

        // Port only: XmlSpecificationReader(), the reader the C# makes when given no sink, which reports to a TraceLogSink.
        XmlSpecificationReader();

        /// <summary>Where the reader and every node it builds report their errors.</summary>
        Services::Log::ILogSink& GetLogSink() const;

        /// <summary>Parses one document into a node tree.</summary>
        /// <returns>True when the document parsed. False after reporting every error found, filed under the source name.</returns>
        bool TryRead(std::string_view text, std::string_view sourceDocumentName, std::shared_ptr<SpecificationNode>& root);

    private:
        // Port only: XDocument and XNode, the parsed document and one piece of it, as System.Xml.Linq hands them to the
        // C#. Each wraps pugixml's types, which only the source file knows, so that no header includes pugixml.
        struct XDocument;
        struct XNode;

        /// <summary>Builds the node for one element and recurses into its children.</summary>
        /// <returns>
        ///     Null when the element or anything beneath it was refused. The children of a refused element are still visited,
        ///     so what is refused beneath it is reported in the same read.
        /// </returns>
        std::shared_ptr<SpecificationNode> BuildNode(const XNode& element, std::string_view sourceDocumentName);

        /// <summary>Gives a node each attribute of its element other than the Type.</summary>
        /// <remarks>
        ///     BuildNode calls this only for an element on which it found no namespace declaration and no attribute in a
        ///     namespace, so every attribute met here is the Type or an attribute for the node.
        /// </remarks>
        /// <returns>False when the element carries a name twice, after reporting each name that it does.</returns>
        bool AddAttributes(const XNode& element, SpecificationNode& node);

        /// <summary>Attaches the comments that stood outside the root element, above it, to the root.</summary>
        void AttachDocumentComments(const XDocument& document, SpecificationNode& root,
                                    std::string_view sourceDocumentName);

        /// <summary>The line a parsed piece of the document started on, or 0 when the parser kept no line info.</summary>
        static int LineOf(const XNode& lineInfo);

        // Port only: RefuseComment, the test AddLeadingComment and AddTrailingComment make before they throw. It keeps the
        // message in _buildProblem and returns true for a comment either would refuse.
        bool RefuseComment(std::string_view text);

        // Port only: DefaultLogSink, the TraceLogSink the C# makes with new when given no sink.
        static Services::Log::TraceLogSink DefaultLogSink;

        // Port only: _buildProblem, the message of the ArgumentException a node member would throw, which the C# catches
        // in TryRead. The C++ tests what the member refuses before calling it, keeps the message here, and unwinds the
        // build to TryRead, which reports it as the catch does. It makes the reader hold the state of one read, so two
        // threads do not read through one reader at once.
        std::optional<std::string> _buildProblem;

        // Backing field of the auto-property above.
        Services::Log::ILogSink* _logSink;
    };
}
