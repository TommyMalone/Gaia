#pragma once

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "Services/Log/ILogSink.h"
#include "Services/Log/TraceLogSink.h"
#include "Spatial/Rotation.h"
#include "Spatial/Vector2.h"
#include "Spatial/Vector3.h"
#include "Specifications/EnumerationTable.h"
#include "Strings/AiString.h"

namespace Gaia::Core::Specifications
{
    /// <summary>
    ///     One element of a configuration, holding its name, its type discriminator, its attributes, and its children.
    ///     Components read their parameters from SpecificationNodes in <see cref="Factories.IAiComponent.Init" />, so they do
    ///     not have to directly parse configuration languages.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         A node is parsed from a document by <see cref="XmlSpecificationReader" /> or built in code through the
    ///         constructor, and either kind is edited through the same members. Each member that changes the node asserts and
    ///         leaves the node unchanged rather than hold what <see cref="XmlSpecificationWriter" /> could not write and the
    ///         reader give back, and its exception tag says what it refuses.
    ///     </para>
    ///     <para>
    ///         A name matches in any casing, since its identity is an <see cref="AiString" />, and the node keeps the
    ///         spelling it was given beside that identity. The writer writes the kept spelling, so what a tree writes depends
    ///         on the tree alone and not on which spelling <see cref="AiStringTable" /> registered first.
    ///     </para>
    ///     <para>
    ///         Every report carries the node's source name and line, and is filed under the source name as the channel of
    ///         <see cref="ILogSink.Write" />, so one file's problems can be filtered from another's.
    ///     </para>
    ///     <para>
    ///         Port: a node is held by a std::shared_ptr, as a tree is edited the way the C# edits it: a child removed from
    ///         its parent lives on in the caller's hand and can be put back. A parent holds its children, and a child names its
    ///         parent with a plain pointer that the parent clears when it is destroyed.
    ///     </para>
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.6.3</seealso>
    /// <seealso>Kevin Dill, "Six Factory System Tricks for Extensibility and Library Reuse", Game AI Pro 3, CRC Press, 2017</seealso>
    class SpecificationNode final
    {
        // Port only: the reader is a friend, so it can ask TextProblem and CommentProblem whether a member would refuse what
        // it is about to pass, where the C# calls the member and catches the ArgumentException.
        friend class XmlSpecificationReader;

    private:
        /// <summary>The name a document writes the type discriminator under, which no attribute may share.</summary>
        // Port: the static readonly field is a function holding the name as a local static.
        static Strings::AiString TypeAttribute();

        std::vector<Strings::AiString> _attributeNames;
        std::unordered_map<Strings::AiString, std::string> _attributes;
        std::vector<std::string> _attributeSpellings;
        std::vector<std::shared_ptr<SpecificationNode>> _children;
        std::vector<std::string> _leadingComments;
        Services::Log::ILogSink* _logSink;
        std::vector<std::string> _trailingComments;

        // Port only: DefaultLogSink, the TraceLogSink the C# makes with new for a node built in code.
        static Services::Log::TraceLogSink DefaultLogSink;

    public:
        /// <summary>Creates a node with no attributes, children or comments, under the given element name and type.</summary>
        /// <remarks>
        ///     The name and the type are fixed from here on, so a component of another type is a new node put in this one's
        ///     place. Empty type text means the element carries no Type. A built node reports through a
        ///     <see cref="TraceLogSink" />, has no source name and is on line 0, so a host that wants a built tree's reports in
        ///     its own sink writes the tree and loads the text.
        /// </remarks>
        /// <exception cref="GAIA_ASSERT">
        ///     The name is empty, holds a colon, is xmlns, or is otherwise not a name XML can
        ///     carry, or the type holds a character XML cannot carry.
        /// </exception>
        explicit SpecificationNode(std::string_view name, std::string_view type = "");

        // Internal to the library.
        /// <summary>Creates a node for <see cref="XmlSpecificationReader" />, which knows the document, the line and the sink.</summary>
        /// <exception cref="GAIA_ASSERT">The name or the type is one the public constructor refuses.</exception>
        SpecificationNode(std::string_view name, std::string_view type, std::string_view sourceDocumentName,
                          int lineNumber, Services::Log::ILogSink& logSink);

        // Port only: the destructor, which clears the parent of every child still held elsewhere, since in C# a child
        // keeps its parent alive and in C++ it cannot.
        ~SpecificationNode();

        // Port only: the deleted copy, which leaves the node without a move as well, since a node is shared by reference in
        // C# and its children name it by address.
        SpecificationNode(const SpecificationNode&) = delete;
        SpecificationNode& operator=(const SpecificationNode&) = delete;

        /// <summary>The element's name, such as Region or Option.</summary>
        Strings::AiString GetName() const;

        /// <summary>The element's name as it was spelled where the node was parsed or built, which is what the writer writes.</summary>
        const std::string& GetNameSpelling() const;

        /// <summary>
        ///     The Type attribute, which picks the component a <see cref="Factories.ComponentFactory{TBase}" /> builds. An
        ///     element that groups children rather than describing a component of its own carries no Type, and reports
        ///     <see cref="AiString.Empty" /> here.
        /// </summary>
        Strings::AiString GetType() const;

        /// <summary>The Type as it was spelled where the node was parsed or built, or empty text for an element with no Type.</summary>
        const std::string& GetTypeSpelling() const;

        /// <summary>The node whose <see cref="GetChildren" /> hold this one, or null for a root and for a node not yet added.</summary>
        /// <remarks>
        ///     Set by AddChild, InsertChild and RemoveChild and by no other member, so a node has one parent at most. Port:
        ///     the destructor of a parent also sets it, to null, in each child still held elsewhere, so a node whose parent was
        ///     freed reports null and can be added under another parent, where the C# parent lives on and the node is refused.
        /// </remarks>
        SpecificationNode* GetParent() const;

        /// <summary>The document this node came from, as it was named to the reader. Empty for a node built in code.</summary>
        const std::string& GetSourceDocumentName() const;

        /// <summary>The line the element started on in its document, or 0 for a node built in code.</summary>
        int GetLineNumber() const;

        /// <summary>The child elements, in document order.</summary>
        const std::vector<std::shared_ptr<SpecificationNode>>& GetChildren() const;

        /// <summary>The names of the attributes this element carries, each as it was spelled when first set, in written order.</summary>
        /// <remarks>
        ///     Document order for a parsed tree. SetAttribute puts a name the element does not carry at the end, and
        ///     InsertAttribute puts it at an index. The Type is not among them.
        /// </remarks>
        const std::vector<std::string>& GetAttributeSpellings() const;

        /// <summary>The comments that stood immediately above this element, in order, without their markers.</summary>
        /// <remarks>
        ///     Comments are designer documentation and no loader reads them, but the node carries them so that a tree written
        ///     back out keeps what its author wrote. The text is kept exactly as it appeared between the markers, surrounding
        ///     spaces included.
        /// </remarks>
        const std::vector<std::string>& GetLeadingComments() const;

        /// <summary>
        ///     The comments that stood inside this element after its last child element, or anywhere inside it when it has no
        ///     child elements, in order, without their markers.
        /// </summary>
        const std::vector<std::string>& GetTrailingComments() const;

        /// <summary>Adds a child node after the children the element already has.</summary>
        /// <exception cref="GAIA_ASSERT">
        ///     The child already has a <see cref="GetParent" />, or is this node or one of its
        ///     ancestors.
        /// </exception>
        void AddChild(std::shared_ptr<SpecificationNode> child);

        /// <summary>Adds a child node at the given index of <see cref="GetChildren" />, moving the later children along by one.</summary>
        /// <remarks>
        ///     A node that already has a parent would be written once under each and read back as two nodes, and a node added
        ///     beneath itself would never finish writing, so both are refused. The second is found by walking up through
        ///     <see cref="GetParent" /> from this node. RemoveChild reports the index that puts a removed child back where it stood.
        /// </remarks>
        /// <exception cref="GAIA_ASSERT">The index is below 0 or above the number of children.</exception>
        /// <exception cref="GAIA_ASSERT">
        ///     The child already has a <see cref="GetParent" />, or is this node or one of its
        ///     ancestors.
        /// </exception>
        void InsertChild(int index, std::shared_ptr<SpecificationNode> child);

        /// <summary>Removes a child node, leaving it without a <see cref="GetParent" />.</summary>
        /// <remarks>
        ///     Port: the node lets go of its std::shared_ptr to the child, so a child that nothing else holds is freed before
        ///     this returns. A caller that means to put it back holds a std::shared_ptr to it first, from
        ///     <see cref="GetChildren" />, rather than a reference reached through <see cref="GetParent" />.
        /// </remarks>
        /// <returns>
        ///     The index the child stood at, which InsertChild takes to put it back, or -1 when it is not a child of this
        ///     node.
        /// </returns>
        int RemoveChild(const SpecificationNode& child);

        /// <summary>Sets an attribute's raw text, adding the attribute after the others when the element does not carry it.</summary>
        /// <remarks>
        ///     The name is matched in any casing. An attribute the element already carries keeps its place and the spelling
        ///     it was first given, and only its value changes.
        /// </remarks>
        /// <exception cref="GAIA_ASSERT">
        ///     The name is one the constructor refuses or is Type in any casing, or the value
        ///     holds a character XML cannot carry.
        /// </exception>
        void SetAttribute(std::string_view name, std::string_view value);

        /// <summary>Adds an attribute the element does not carry at the given index of <see cref="GetAttributeSpellings" />.</summary>
        /// <remarks>What puts a removed attribute back where it stood, under the spelling it had.</remarks>
        /// <exception cref="GAIA_ASSERT">The index is below 0 or above the number of attributes.</exception>
        /// <exception cref="GAIA_ASSERT">
        ///     The name is one the constructor refuses, is Type in any casing, or is one the
        ///     element already carries in any casing, or the value holds a character XML cannot carry.
        /// </exception>
        void InsertAttribute(int index, std::string_view name, std::string_view value);

        /// <summary>Removes the named attribute, if the element carries it.</summary>
        /// <returns>True when the element carried the attribute.</returns>
        bool RemoveAttribute(Strings::AiString name);

        /// <summary>Adds a comment below the ones that already stand above this element.</summary>
        /// <exception cref="GAIA_ASSERT">
        ///     The text holds two hyphens in a row, ends with a hyphen, or holds a carriage return
        ///     or another character an XML comment cannot carry.
        /// </exception>
        void AddLeadingComment(std::string_view text);

        /// <summary>
        ///     Adds a comment below the ones that already stand inside this element, after its last child element or, when it
        ///     has no child elements, anywhere inside it.
        /// </summary>
        /// <exception cref="GAIA_ASSERT">
        ///     The text holds two hyphens in a row, ends with a hyphen, or holds a carriage return
        ///     or another character an XML comment cannot carry.
        /// </exception>
        void AddTrailingComment(std::string_view text);

        /// <summary>Removes every comment in <see cref="GetLeadingComments" />.</summary>
        void ClearLeadingComments();

        /// <summary>Removes every comment in <see cref="GetTrailingComments" />.</summary>
        void ClearTrailingComments();

        /// <summary>Reports the place of the named attribute in <see cref="GetAttributeSpellings" />.</summary>
        /// <returns>The index, or -1 when the element does not carry the attribute.</returns>
        int IndexOfAttribute(Strings::AiString name) const;

        // Internal to the library.
        /// <summary>
        ///     The raw text of the attribute at the given index of <see cref="GetAttributeSpellings" />, for
        ///     <see cref="XmlSpecificationWriter" />. A component's Init reads through the typed accessors.
        /// </summary>
        const std::string& AttributeTextAt(int index) const;

        // Internal to the library.
        /// <summary>
        ///     The name of the attribute at the given index of <see cref="GetAttributeSpellings" />, for the factory's check
        ///     against a description, which compares names by identity.
        /// </summary>
        Strings::AiString AttributeNameAt(int index) const;

        /// <summary>Reports whether the element carries the named attribute.</summary>
        /// <remarks>
        ///     What a component's Init calls before reading an optional attribute. TryGetFloat and its siblings return false
        ///     for an absent attribute and for malformed text alike, so their result cannot tell the Init whether to keep the
        ///     attribute's default or to fail the load. The Init checks HasAttribute first, keeps the default when the attribute
        ///     is absent, and otherwise reads the attribute with ReadFloat or its siblings, which report malformed text and return
        ///     false.
        /// </remarks>
        bool HasAttribute(Strings::AiString name) const;

        /// <summary>Reads an optional bool attribute. Absence is silent, malformed text is reported.</summary>
        bool TryGetBool(Strings::AiString name, bool& value) const;

        /// <summary>Reads a required bool attribute. Absence and malformed text are both reported.</summary>
        bool ReadBool(Strings::AiString name, bool& value) const;

        /// <summary>Reads an optional float attribute. Absence is silent, malformed text is reported.</summary>
        bool TryGetFloat(Strings::AiString name, float& value) const;

        /// <summary>Reads a required float attribute. Absence and malformed text are both reported.</summary>
        bool ReadFloat(Strings::AiString name, float& value) const;

        /// <summary>Reads an optional int attribute. Absence is silent, malformed text is reported.</summary>
        bool TryGetInt(Strings::AiString name, int& value) const;

        /// <summary>Reads a required int attribute. Absence and malformed text are both reported.</summary>
        bool ReadInt(Strings::AiString name, int& value) const;

        /// <summary>Reads an optional string attribute. Absence is silent. No text is malformed.</summary>
        bool TryGetString(Strings::AiString name, std::string& value) const;

        /// <summary>Reads a required string attribute. Absence is reported. No text is malformed.</summary>
        bool ReadString(Strings::AiString name, std::string& value) const;

        /// <summary>Reads an optional point-in-a-plane attribute. Absence is silent, malformed text is reported.</summary>
        bool TryGetVector2(Strings::AiString name, Spatial::Vector2& value) const;

        /// <summary>Reads a required point-in-a-plane attribute. Absence and malformed text are both reported.</summary>
        bool ReadVector2(Strings::AiString name, Spatial::Vector2& value) const;

        /// <summary>Reads an optional position attribute. Absence is silent, malformed text is reported.</summary>
        bool TryGetVector3(Strings::AiString name, Spatial::Vector3& value) const;

        /// <summary>Reads a required position attribute. Absence and malformed text are both reported.</summary>
        bool ReadVector3(Strings::AiString name, Spatial::Vector3& value) const;

        /// <summary>
        ///     Reads an optional orientation attribute, written as pitch, yaw and roll in degrees. Absence is silent,
        ///     malformed text is reported.
        /// </summary>
        bool TryGetRotation(Strings::AiString name, Spatial::Rotation& value) const;

        /// <summary>
        ///     Reads a required orientation attribute, written as pitch, yaw and roll in degrees. Absence and malformed text
        ///     are both reported.
        /// </summary>
        bool ReadRotation(Strings::AiString name, Spatial::Rotation& value) const;

        /// <summary>
        ///     Reads an optional enumeration attribute, one of the type's member names in any casing. Absence is silent,
        ///     malformed text is reported.
        /// </summary>
        /// <remarks>
        ///     Text reads as it does through ReadEnumeration. An absent attribute leaves the zero value, which need not be a
        ///     member, so an attribute whose default is another member is read through HasAttribute and then ReadEnumeration.
        /// </remarks>
        /// <typeparam name="TEnum">The enumeration whose member names the attribute holds.</typeparam>
        /// <exception cref="GAIA_ASSERT">
        ///     The enumeration carries the Flags attribute, has no members, or has two member
        ///     names that differ only in casing, so a file could not name each member by its name.
        /// </exception>
        template <typename TEnum>
        bool TryGetEnumeration(Strings::AiString name, TEnum& value) const;

        /// <summary>
        ///     Reads a required enumeration attribute, one of the type's member names in any casing. Absence and malformed
        ///     text are both reported.
        /// </summary>
        /// <remarks>
        ///     Only a whole name reads, so a number, names joined by commas, empty text and a name with spaces around it are
        ///     malformed, where Enum.TryParse would read all but the empty text. The names are the choices
        ///     AttributeDescription.Enumeration lists for the same type, in the same order, and a malformed report names them all.
        /// </remarks>
        /// <typeparam name="TEnum">The enumeration whose member names the attribute holds.</typeparam>
        /// <exception cref="GAIA_ASSERT">
        ///     The enumeration carries the Flags attribute, has no members, or has two member
        ///     names that differ only in casing, so a file could not name each member by its name.
        /// </exception>
        template <typename TEnum>
        bool ReadEnumeration(Strings::AiString name, TEnum& value) const;

    private:
        /// <summary>Reads the text through <see cref="ValueParsing.TryParseBool" />, reporting what it refuses.</summary>
        bool TryParseBool(Strings::AiString name, std::string_view text, bool& value) const;

        /// <summary>Reads the text through <see cref="ValueParsing.TryParseFloat" />, reporting what it refuses.</summary>
        bool TryParseFloat(Strings::AiString name, std::string_view text, float& value) const;

        /// <summary>Reads the text through <see cref="ValueParsing.TryParseInt" />, reporting what it refuses.</summary>
        bool TryParseInt(Strings::AiString name, std::string_view text, int& value) const;

        /// <summary>Reads the text through <see cref="ValueParsing.TryParseVector2" />, reporting what it refuses.</summary>
        bool TryParseVector2(Strings::AiString name, std::string_view text, Spatial::Vector2& value) const;

        /// <summary>Reads the text through <see cref="ValueParsing.TryParseVector3" />, reporting what it refuses.</summary>
        bool TryParseVector3(Strings::AiString name, std::string_view text, Spatial::Vector3& value) const;

        /// <summary>
        ///     Reads the angles through <see cref="ValueParsing.TryParseRotation" /> and builds the rotation they describe,
        ///     reporting what it refuses.
        /// </summary>
        bool TryParseRotation(Strings::AiString name, std::string_view text, Spatial::Rotation& value) const;

        /// <summary>
        ///     Matches the text to one of the table's names through <see cref="ValueParsing.TryMatchChoice" />, reporting
        ///     anything else with every name listed.
        /// </summary>
        template <typename TEnum>
        bool TryParseEnumeration(const EnumerationTable<TEnum>& table, Strings::AiString name, std::string_view text,
                                 TEnum& value) const;

        /// <summary>Reports a required attribute the element does not carry.</summary>
        void ReportMissing(Strings::AiString name) const;

    public:
        /// <summary>Reports two attributes on one element that both decide one value.</summary>
        /// <remarks>
        ///     Public so that a game's component can refuse a combination it cannot resolve, such as a veto and a multiplier.
        ///     It reports in the form every load error against an element takes, opening with the element's line and its name as
        ///     the document spells it.
        /// </remarks>
        void ReportConflict(Strings::AiString name, Strings::AiString other) const;

        /// <summary>Reports an attribute whose text cannot be read as the kind that was asked for.</summary>
        /// <remarks>
        ///     Public so that a game's component can refuse a value that parsed but has no meaning the configuration could
        ///     intend, such as a negative multiplier. It reports in the form every load error against an element takes, opening
        ///     with the element's line and its name as the document spells it.
        /// </remarks>
        void ReportMalformed(Strings::AiString name, std::string_view text, std::string_view expected) const;

    private:
        /// <summary>Refuses a name no attribute may have, and converts one that passes to its identity.</summary>
        /// <exception cref="GAIA_ASSERT">NameProblem finds a problem with the name, or the name is Type in any casing.</exception>
        // Port: returns no identity after the assert, where the C# throws, so the caller leaves the node unchanged.
        static std::optional<Strings::AiString> RequireAttributeName(std::string_view name);

        /// <summary>Refuses an attribute value XML cannot carry.</summary>
        /// <exception cref="GAIA_ASSERT">TextProblem finds a problem with the value.</exception>
        // Port: returns false after the assert, where the C# throws, so the caller leaves the node unchanged.
        static bool RequireValue(std::string_view value);

        /// <summary>Refuses a comment an XML comment cannot carry.</summary>
        /// <exception cref="GAIA_ASSERT">CommentProblem finds a problem with the text.</exception>
        // Port: returns false after the assert, where the C# throws, so the caller leaves the node unchanged.
        static bool RequireComment(std::string_view text);

    public:
        // Internal to the library.
        /// <summary>Reports whether a name is the Type's, in any casing, which makes it the discriminator and never an attribute.</summary>
        static bool IsTypeName(std::string_view name);

        // Internal to the library.
        /// <summary>Asks whether an element or attribute name is one the writer can write and the reader give back.</summary>
        /// <remarks>
        ///     The answer depends on the spelling given and on nothing <see cref="AiStringTable" /> holds, since two
        ///     spellings of one name can differ in whether XML takes them. A colon and the name xmlns are refused because either
        ///     one makes the written text use an XML namespace, which the reader refuses. XMLNS in any other casing is an ordinary
        ///     name to XML.
        /// </remarks>
        /// <returns>Null for a name that passes. Otherwise the rest of a sentence whose subject is the name, saying what is wrong.</returns>
        static std::optional<std::string> NameProblem(std::string_view name);

    private:
        /// <summary>Asks whether an attribute value or a Type holds only characters XML can carry.</summary>
        /// <remarks>
        ///     Port: bytes that are not well formed UTF-8, the C++ form of a lone surrogate, are named as bytes rather than
        ///     as a character, when no character XML cannot carry stands before them.
        /// </remarks>
        /// <returns>
        ///     Null for text that passes. Otherwise the rest of a sentence whose subject is the text, naming the first
        ///     character that is wrong.
        /// </returns>
        static std::optional<std::string> TextProblem(std::string_view text);

        /// <summary>Asks whether a comment's text is text an XML comment can carry and the reader give back unchanged.</summary>
        /// <remarks>
        ///     XML ends a comment at two hyphens, so a comment holds no two in a row and none at its end, where the closing
        ///     marker would complete the pair. A parser turns a carriage return into a line feed, so a comment that held one would
        ///     read back as different text.
        /// </remarks>
        /// <returns>
        ///     Null for text that passes. Otherwise the rest of a sentence whose subject is the comment, saying what is
        ///     wrong.
        /// </returns>
        static std::optional<std::string> CommentProblem(std::string_view text);

        // Port only: TryGetText, Dictionary.TryGetValue on the attributes handing back a view of the text rather than a
        // copy, so a read allocates nothing, as in C#.
        bool TryGetText(Strings::AiString name, std::string_view& text) const;

        // Backing fields of the auto-properties above.
        Strings::AiString _name;
        std::string _nameSpelling;
        Strings::AiString _type;
        std::string _typeSpelling;
        SpecificationNode* _parent = nullptr;
        std::string _sourceDocumentName;
        int _lineNumber = 0;
    };
}

#include "Specifications/SpecificationNode.inl"
