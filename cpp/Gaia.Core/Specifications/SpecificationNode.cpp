#include "Specifications/SpecificationNode.h"

#include <algorithm>
#include <cstddef>
#include <iterator>

#include "Porting/GaiaAssert.h"
#include "Porting/Invariant.h"
#include "Porting/Utf16.h"
#include "Porting/XmlCharacters.h"
#include "Services/Log/LogSinkExtensions.h"
#include "Specifications/ValueParsing.h"

namespace Gaia::Core::Specifications
{
    using Services::Log::ILogSink;
    using Strings::AiString;

    constinit Services::Log::TraceLogSink SpecificationNode::DefaultLogSink;

    AiString SpecificationNode::TypeAttribute()
    {
        static const AiString typeAttribute = "Type";
        return typeAttribute;
    }

    SpecificationNode::SpecificationNode(std::string_view name, std::string_view type)
        : SpecificationNode(name, type, "", 0, DefaultLogSink)
    {
    }

    SpecificationNode::SpecificationNode(std::string_view name, std::string_view type,
                                         std::string_view sourceDocumentName, int lineNumber, ILogSink& logSink)
    {
        std::optional<std::string> nameProblem = NameProblem(name);

        if (nameProblem.has_value())
        {
            GAIA_ASSERT(!nameProblem.has_value(), "The element name \"" + std::string(name) + "\" " + *nameProblem + ".");
            // Port only: once the assert is compiled out, the node keeps the name as given, where the C# makes no node. A
            // tree holding it writes text the reader refuses, which is where the C++ reports it then.
        }

        std::optional<std::string> typeProblem = TextProblem(type);

        if (typeProblem.has_value())
        {
            GAIA_ASSERT(!typeProblem.has_value(), "The type " + *typeProblem + ".");
            // Port only: once the assert is compiled out, the node keeps the type as given, where the C# makes no node, as
            // it keeps a refused name.
        }

        _name = name;
        _nameSpelling = name;
        _type = type;
        _typeSpelling = type;
        _sourceDocumentName = sourceDocumentName;
        _lineNumber = lineNumber;
        _logSink = &logSink;
    }

    SpecificationNode::~SpecificationNode()
    {
        // Port only: a child someone else still holds stops naming this node, which is about to be gone.
        for (const std::shared_ptr<SpecificationNode>& child : _children)
        {
            child->_parent = nullptr;
        }
    }

    AiString SpecificationNode::GetName() const
    {
        return _name;
    }

    const std::string& SpecificationNode::GetNameSpelling() const
    {
        return _nameSpelling;
    }

    AiString SpecificationNode::GetType() const
    {
        return _type;
    }

    const std::string& SpecificationNode::GetTypeSpelling() const
    {
        return _typeSpelling;
    }

    SpecificationNode* SpecificationNode::GetParent() const
    {
        return _parent;
    }

    const std::string& SpecificationNode::GetSourceDocumentName() const
    {
        return _sourceDocumentName;
    }

    int SpecificationNode::GetLineNumber() const
    {
        return _lineNumber;
    }

    const std::vector<std::shared_ptr<SpecificationNode>>& SpecificationNode::GetChildren() const
    {
        return _children;
    }

    const std::vector<std::string>& SpecificationNode::GetAttributeSpellings() const
    {
        return _attributeSpellings;
    }

    const std::vector<std::string>& SpecificationNode::GetLeadingComments() const
    {
        return _leadingComments;
    }

    const std::vector<std::string>& SpecificationNode::GetTrailingComments() const
    {
        return _trailingComments;
    }

    void SpecificationNode::AddChild(std::shared_ptr<SpecificationNode> child)
    {
        InsertChild(static_cast<int>(_children.size()), std::move(child));
    }

    void SpecificationNode::InsertChild(int index, std::shared_ptr<SpecificationNode> child)
    {
        if (index < 0 || index > static_cast<int>(_children.size()))
        {
            GAIA_ASSERT(index >= 0 && index <= static_cast<int>(_children.size()),
                        "a child is inserted at an index from 0 to the " + Porting::FormatInvariant(static_cast<int>(_children.size())) +
                            " children the element has");
            // Port only: once the assert is compiled out, the child is not added.
            return;
        }

        if (child == nullptr)
        {
            GAIA_ASSERT(child != nullptr, "The child is null.");
            // Port only: a null child, which the C# reads child.Parent of and fails with a NullReferenceException. The
            // node is left unchanged.
            return;
        }

        if (child->GetParent() != nullptr)
        {
            GAIA_ASSERT(child->GetParent() == nullptr,
                        "The " + child->GetNameSpelling() + " node is already a child of a " +
                            child->GetParent()->GetNameSpelling() +
                            " node. A node has one parent, so it is removed from that one first.");
            // Port only: once the assert is compiled out, the child is not added.
            return;
        }

        for (const SpecificationNode* ancestor = this; ancestor != nullptr; ancestor = ancestor->GetParent())
        {
            if (ancestor == child.get())
            {
                GAIA_ASSERT(ancestor != child.get(),
                            "The " + child->GetNameSpelling() +
                                " node is the node it is being added to, or one of that node's ancestors.");
                // Port only: once the assert is compiled out, the child is not added.
                return;
            }
        }

        _children.insert(_children.begin() + index, child);
        child->_parent = this;
    }

    int SpecificationNode::RemoveChild(const SpecificationNode& child)
    {
        auto found = std::find_if(_children.begin(), _children.end(),
                                  [&child](const std::shared_ptr<SpecificationNode>& held)
                                  {
                                      return held.get() == &child;
                                  });
        int index = found == _children.end() ? -1 : static_cast<int>(std::distance(_children.begin(), found));

        if (index < 0)
        {
            return -1;
        }

        // Port only: the child is held here until it has no parent, in case this node held the last reference to it.
        std::shared_ptr<SpecificationNode> removed = _children[static_cast<std::size_t>(index)];
        _children.erase(_children.begin() + index);
        removed->_parent = nullptr;
        return index;
    }

    void SpecificationNode::SetAttribute(std::string_view name, std::string_view value)
    {
        std::optional<AiString> identity = RequireAttributeName(name);

        // Port only: a name RequireAttributeName refused, after its assert, leaves the node unchanged.
        if (!identity.has_value())
        {
            return;
        }

        // Port only: a value RequireValue refused, after its assert, leaves the node unchanged.
        if (!RequireValue(value))
        {
            return;
        }

        if (!_attributes.contains(*identity))
        {
            _attributeNames.push_back(*identity);
            _attributeSpellings.emplace_back(name);
        }

        _attributes[*identity] = value;
    }

    void SpecificationNode::InsertAttribute(int index, std::string_view name, std::string_view value)
    {
        if (index < 0 || index > static_cast<int>(_attributeNames.size()))
        {
            GAIA_ASSERT(index >= 0 && index <= static_cast<int>(_attributeNames.size()),
                        "an attribute is inserted at an index from 0 to the " +
                            Porting::FormatInvariant(static_cast<int>(_attributeNames.size())) +
                            " attributes the element has");
            // Port only: once the assert is compiled out, the attribute is not added.
            return;
        }

        std::optional<AiString> identity = RequireAttributeName(name);

        // Port only: a name RequireAttributeName refused, after its assert, leaves the node unchanged.
        if (!identity.has_value())
        {
            return;
        }

        // Port only: a value RequireValue refused, after its assert, leaves the node unchanged.
        if (!RequireValue(value))
        {
            return;
        }

        if (_attributes.contains(*identity))
        {
            GAIA_ASSERT(!_attributes.contains(*identity),
                        "The element already carries \"" + std::string(name) + "\" as \"" +
                            _attributeSpellings[static_cast<std::size_t>(IndexOfAttribute(*identity))] +
                            "\". An element carries a name once, in whatever casing.");
            // Port only: once the assert is compiled out, the attribute is not added.
            return;
        }

        _attributeNames.insert(_attributeNames.begin() + index, *identity);
        _attributeSpellings.insert(_attributeSpellings.begin() + index, std::string(name));
        _attributes[*identity] = value;
    }

    bool SpecificationNode::RemoveAttribute(AiString name)
    {
        int index = IndexOfAttribute(name);

        if (index < 0)
        {
            return false;
        }

        _attributeNames.erase(_attributeNames.begin() + index);
        _attributeSpellings.erase(_attributeSpellings.begin() + index);
        _attributes.erase(name);
        return true;
    }

    void SpecificationNode::AddLeadingComment(std::string_view text)
    {
        // Port only: a comment RequireComment refused, after its assert, is not added.
        if (!RequireComment(text))
        {
            return;
        }

        _leadingComments.emplace_back(text);
    }

    void SpecificationNode::AddTrailingComment(std::string_view text)
    {
        // Port only: a comment RequireComment refused, after its assert, is not added.
        if (!RequireComment(text))
        {
            return;
        }

        _trailingComments.emplace_back(text);
    }

    void SpecificationNode::ClearLeadingComments()
    {
        _leadingComments.clear();
    }

    void SpecificationNode::ClearTrailingComments()
    {
        _trailingComments.clear();
    }

    int SpecificationNode::IndexOfAttribute(AiString name) const
    {
        auto found = std::find(_attributeNames.begin(), _attributeNames.end(), name);
        return found == _attributeNames.end() ? -1 : static_cast<int>(std::distance(_attributeNames.begin(), found));
    }

    const std::string& SpecificationNode::AttributeTextAt(int index) const
    {
        // Port only: an index outside the attributes, which the C# list indexer refuses with an
        // ArgumentOutOfRangeException. The safe value is empty text.
        static const std::string noText;

        if (index < 0 || index >= static_cast<int>(_attributeNames.size()))
        {
            GAIA_ASSERT(index >= 0 && index < static_cast<int>(_attributeNames.size()),
                        "Index was out of range. Must be non-negative and less than the size of the collection.");
            return noText;
        }

        return _attributes.find(_attributeNames[static_cast<std::size_t>(index)])->second;
    }

    AiString SpecificationNode::AttributeNameAt(int index) const
    {
        // Port only: an index outside the attributes, which the C# list indexer refuses with an
        // ArgumentOutOfRangeException. The safe value is the empty name.
        if (index < 0 || index >= static_cast<int>(_attributeNames.size()))
        {
            GAIA_ASSERT(index >= 0 && index < static_cast<int>(_attributeNames.size()),
                        "Index was out of range. Must be non-negative and less than the size of the collection.");
            return AiString::Empty;
        }

        return _attributeNames[static_cast<std::size_t>(index)];
    }

    bool SpecificationNode::HasAttribute(AiString name) const
    {
        return _attributes.contains(name);
    }

    bool SpecificationNode::TryGetBool(AiString name, bool& value) const
    {
        value = false;
        // Port only: the local the C# declares inside the call as out string? text.
        std::string_view text;
        return TryGetText(name, text) && TryParseBool(name, text, value);
    }

    bool SpecificationNode::ReadBool(AiString name, bool& value) const
    {
        value = false;
        // Port only: the local the C# declares inside the call as out string? text.
        std::string_view text;

        if (!TryGetText(name, text))
        {
            ReportMissing(name);
            return false;
        }

        return TryParseBool(name, text, value);
    }

    bool SpecificationNode::TryGetFloat(AiString name, float& value) const
    {
        value = 0.0f;
        // Port only: the local the C# declares inside the call as out string? text.
        std::string_view text;
        return TryGetText(name, text) && TryParseFloat(name, text, value);
    }

    bool SpecificationNode::ReadFloat(AiString name, float& value) const
    {
        value = 0.0f;
        // Port only: the local the C# declares inside the call as out string? text.
        std::string_view text;

        if (!TryGetText(name, text))
        {
            ReportMissing(name);
            return false;
        }

        return TryParseFloat(name, text, value);
    }

    bool SpecificationNode::TryGetInt(AiString name, int& value) const
    {
        value = 0;
        // Port only: the local the C# declares inside the call as out string? text.
        std::string_view text;
        return TryGetText(name, text) && TryParseInt(name, text, value);
    }

    bool SpecificationNode::ReadInt(AiString name, int& value) const
    {
        value = 0;
        // Port only: the local the C# declares inside the call as out string? text.
        std::string_view text;

        if (!TryGetText(name, text))
        {
            ReportMissing(name);
            return false;
        }

        return TryParseInt(name, text, value);
    }

    bool SpecificationNode::TryGetString(AiString name, std::string& value) const
    {
        // Port only: the local the C# declares inside the call as out string? text.
        std::string_view text;

        if (TryGetText(name, text))
        {
            value = text;
            return true;
        }

        value = std::string();
        return false;
    }

    bool SpecificationNode::ReadString(AiString name, std::string& value) const
    {
        if (TryGetString(name, value))
        {
            return true;
        }

        ReportMissing(name);
        return false;
    }

    bool SpecificationNode::TryGetVector2(AiString name, Spatial::Vector2& value) const
    {
        value = Spatial::Vector2();
        // Port only: the local the C# declares inside the call as out string? text.
        std::string_view text;
        return TryGetText(name, text) && TryParseVector2(name, text, value);
    }

    bool SpecificationNode::ReadVector2(AiString name, Spatial::Vector2& value) const
    {
        value = Spatial::Vector2();
        // Port only: the local the C# declares inside the call as out string? text.
        std::string_view text;

        if (!TryGetText(name, text))
        {
            ReportMissing(name);
            return false;
        }

        return TryParseVector2(name, text, value);
    }

    bool SpecificationNode::TryGetVector3(AiString name, Spatial::Vector3& value) const
    {
        value = Spatial::Vector3();
        // Port only: the local the C# declares inside the call as out string? text.
        std::string_view text;
        return TryGetText(name, text) && TryParseVector3(name, text, value);
    }

    bool SpecificationNode::ReadVector3(AiString name, Spatial::Vector3& value) const
    {
        value = Spatial::Vector3();
        // Port only: the local the C# declares inside the call as out string? text.
        std::string_view text;

        if (!TryGetText(name, text))
        {
            ReportMissing(name);
            return false;
        }

        return TryParseVector3(name, text, value);
    }

    bool SpecificationNode::TryGetRotation(AiString name, Spatial::Rotation& value) const
    {
        value = Spatial::Rotation();
        // Port only: the local the C# declares inside the call as out string? text.
        std::string_view text;
        return TryGetText(name, text) && TryParseRotation(name, text, value);
    }

    bool SpecificationNode::ReadRotation(AiString name, Spatial::Rotation& value) const
    {
        value = Spatial::Rotation();
        // Port only: the local the C# declares inside the call as out string? text.
        std::string_view text;

        if (!TryGetText(name, text))
        {
            ReportMissing(name);
            return false;
        }

        return TryParseRotation(name, text, value);
    }

    bool SpecificationNode::TryParseBool(AiString name, std::string_view text, bool& value) const
    {
        if (ValueParsing::TryParseBool(text, value))
        {
            return true;
        }

        ReportMalformed(name, text, "true or false");
        return false;
    }

    bool SpecificationNode::TryParseFloat(AiString name, std::string_view text, float& value) const
    {
        if (ValueParsing::TryParseFloat(text, value))
        {
            return true;
        }

        ReportMalformed(name, text, "a number");
        return false;
    }

    bool SpecificationNode::TryParseInt(AiString name, std::string_view text, int& value) const
    {
        if (ValueParsing::TryParseInt(text, value))
        {
            return true;
        }

        ReportMalformed(name, text, "a whole number");
        return false;
    }

    bool SpecificationNode::TryParseVector2(AiString name, std::string_view text, Spatial::Vector2& value) const
    {
        if (ValueParsing::TryParseVector2(text, value))
        {
            return true;
        }

        ReportMalformed(name, text, "a tuple like (0, 1.5)");
        return false;
    }

    bool SpecificationNode::TryParseVector3(AiString name, std::string_view text, Spatial::Vector3& value) const
    {
        if (ValueParsing::TryParseVector3(text, value))
        {
            return true;
        }

        ReportMalformed(name, text, "a tuple like (0, 1.5, 300)");
        return false;
    }

    bool SpecificationNode::TryParseRotation(AiString name, std::string_view text, Spatial::Rotation& value) const
    {
        // Port only: the locals the C# declares inside the call as out float pitch, out float yaw and out float roll.
        float pitch = 0.0f;
        float yaw = 0.0f;
        float roll = 0.0f;

        if (ValueParsing::TryParseRotation(text, pitch, yaw, roll))
        {
            value = Spatial::Rotation::FromEulerAngles(pitch, yaw, roll);
            return true;
        }

        ReportMalformed(name, text, "pitch, yaw and roll in degrees like (0, 45, 0)");
        value = Spatial::Rotation();
        return false;
    }

    void SpecificationNode::ReportMissing(AiString name) const
    {
        Services::Log::LogError(*_logSink, _sourceDocumentName,
                                "Line " + Porting::FormatInvariant(_lineNumber) + ", the " + _nameSpelling +
                                    " element has no " + name.GetText() + " attribute");
    }

    void SpecificationNode::ReportConflict(AiString name, AiString other) const
    {
        Services::Log::LogError(*_logSink, _sourceDocumentName,
                                "Line " + Porting::FormatInvariant(_lineNumber) + ", the " + _nameSpelling +
                                    " element mixes " + name.GetText() + " with " + other.GetText());
    }

    void SpecificationNode::ReportMalformed(AiString name, std::string_view text, std::string_view expected) const
    {
        Services::Log::LogError(*_logSink, _sourceDocumentName,
                                "Line " + Porting::FormatInvariant(_lineNumber) + ", the " + _nameSpelling +
                                    " element's " + name.GetText() + " is not " + std::string(expected) +
                                    ", it reads \"" + std::string(text) + "\"");
    }

    std::optional<AiString> SpecificationNode::RequireAttributeName(std::string_view name)
    {
        std::optional<std::string> problem = NameProblem(name);

        if (problem.has_value())
        {
            GAIA_ASSERT(!problem.has_value(), "The attribute name \"" + std::string(name) + "\" " + *problem + ".");
            return std::nullopt;
        }

        if (IsTypeName(name))
        {
            GAIA_ASSERT(!IsTypeName(name),
                        "The attribute name \"" + std::string(name) +
                            "\" is the Type, which is fixed when the node is built and is not an attribute.");
            return std::nullopt;
        }

        return AiString(name);
    }

    bool SpecificationNode::RequireValue(std::string_view value)
    {
        std::optional<std::string> problem = TextProblem(value);

        if (problem.has_value())
        {
            GAIA_ASSERT(!problem.has_value(), "The value " + *problem + ".");
            return false;
        }

        return true;
    }

    bool SpecificationNode::RequireComment(std::string_view text)
    {
        std::optional<std::string> problem = CommentProblem(text);

        if (problem.has_value())
        {
            GAIA_ASSERT(!problem.has_value(), "The comment " + *problem + ".");
            return false;
        }

        return true;
    }

    bool SpecificationNode::IsTypeName(std::string_view name)
    {
        // Port only: the Type's name is registered before the name asked about, so that AiStringTable meets the casing
        // Type first. The C# static field is set before IsTypeName runs, which a constructor registering a name may
        // precede, and the C++ promises no more than that.
        const AiString typeAttribute = TypeAttribute();
        AiString identity = name;
        return identity == typeAttribute;
    }

    std::optional<std::string> SpecificationNode::NameProblem(std::string_view name)
    {
        if (name.empty())
        {
            return "is empty";
        }

        if (name.find(':') != std::string_view::npos)
        {
            return "holds a colon, which XML reads as a namespace prefix, and Gaia reads no XML namespace";
        }

        if (name == "xmlns")
        {
            return "is what XML declares a namespace with, and Gaia reads no XML namespace";
        }

        // Port: the name is read into the UTF-16 code units C# indexes, as TextProblem reads its text, so name[0] is the
        // first unit and the loop walks the rest by index.
        std::u16string units;

        for (Porting::Utf16Reader reader(name); reader.MoveNext();)
        {
            units.push_back(reader.GetCurrent());
        }

        bool isName = Porting::IsStartNCNameChar(units[0]);

        for (std::size_t index = 1; isName && index < units.size(); index++)
        {
            isName = Porting::IsNCNameChar(units[index]);
        }

        return isName ? std::nullopt : std::optional<std::string>("is not a name XML can carry");
    }

    std::optional<std::string> SpecificationNode::TextProblem(std::string_view text)
    {
        // Port only: text that is not well-formed UTF-8 is the C++ form of a C# string holding a lone surrogate, the one
        // kind of text a C# string holds and no XML document can. The characters before the first such byte are read
        // first, so a character XML cannot carry that stands before it is named, as the C# names it.
        std::size_t illFormed = Porting::FindIllFormedUtf8(text);

        // Port: the text is read into the UTF-16 code units C# indexes, so the loop can look one unit ahead as the C#
        // does.
        std::u16string units;

        for (Porting::Utf16Reader reader(text.substr(0, illFormed)); reader.MoveNext();)
        {
            units.push_back(reader.GetCurrent());
        }

        for (std::size_t index = 0; index < units.size(); index++)
        {
            char16_t character = units[index];

            if (Porting::IsXmlChar(character))
            {
                continue;
            }

            // A character numbered above U+FFFF is two chars, which XML carries only as the high half followed by
            // the low half.
            if (index + 1 < units.size() && Porting::IsXmlSurrogatePair(units[index + 1], character))
            {
                index++;
                continue;
            }

            return "holds U+" + Porting::FormatInvariantHex(static_cast<int>(character), 4) +
                   ", a character XML cannot carry";
        }

        // Port only: the bytes that are not UTF-8, which the C# meets as the lone surrogate.
        if (illFormed != text.size())
        {
            return "holds bytes that are not UTF-8, which XML cannot carry";
        }

        return std::nullopt;
    }

    std::optional<std::string> SpecificationNode::CommentProblem(std::string_view text)
    {
        std::optional<std::string> problem = TextProblem(text);

        if (problem.has_value())
        {
            return problem;
        }

        if (text.find("--") != std::string_view::npos)
        {
            return "holds two hyphens in a row, which XML allows only where a comment ends";
        }

        if (text.ends_with("-"))
        {
            return "ends with a hyphen, which would join the closing marker's two";
        }

        if (text.find('\r') != std::string_view::npos)
        {
            return "holds a carriage return, which a parser turns into a line feed";
        }

        return std::nullopt;
    }

    bool SpecificationNode::TryGetText(AiString name, std::string_view& text) const
    {
        auto found = _attributes.find(name);

        if (found == _attributes.end())
        {
            text = std::string_view();
            return false;
        }

        text = found->second;
        return true;
    }
}
