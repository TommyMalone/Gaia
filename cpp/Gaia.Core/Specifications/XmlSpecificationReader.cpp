#include "Specifications/XmlSpecificationReader.h"

#include <pugixml.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "Porting/Invariant.h"
#include "Porting/NumberParsing.h"
#include "Porting/Utf16.h"
#include "Porting/XmlCharacters.h"
#include "Services/Log/LogSinkExtensions.h"

namespace Gaia::Core::Specifications
{
    using Services::Log::ILogSink;

    namespace
    {
        // Port only: XmlException, what XDocument.Parse throws for text that is not a well formed document: the line it
        // names, 0 for text with no root element, and the description the C++ gives in place of .NET's sentence.
        struct XmlException
        {
            int LineNumber = 0;
            std::string Message;
        };

        // Port only: XName, an element's or an attribute's name as System.Xml.Linq splits it, the local name and the
        // namespace the prefix stands for, empty for none.
        struct XName
        {
            std::string_view LocalName;
            std::string_view NamespaceName;
        };

        // Port only: XAttribute, one attribute as System.Xml.Linq hands it to the C#.
        struct XAttribute
        {
            XName Name;
            std::string_view Value;
            bool IsNamespaceDeclaration = false;
        };

        // Port only: from here to the end of the anonymous namespace, what stands in for XDocument.Parse. pugixml
        // parses the text into a tree and refuses much of what is not XML. These checks refuse the rest of what .NET's
        // parser refuses, each at the offset .NET names, so that a refused document is reported at the same line.

        constexpr std::string_view XmlNamespaceName = "http://www.w3.org/XML/1998/namespace";
        constexpr std::string_view XmlnsNamespaceName = "http://www.w3.org/2000/xmlns/";
        constexpr std::size_t NoOffset = std::string_view::npos;

        constexpr unsigned int ParseOptions = pugi::parse_cdata | pugi::parse_escapes | pugi::parse_wconv_attribute |
                                              pugi::parse_eol | pugi::parse_comments | pugi::parse_pi |
                                              pugi::parse_declaration | pugi::parse_doctype | pugi::parse_fragment;

        /// <summary>The first error found, by the order in which .NET's parser would meet it.</summary>
        class EarliestError
        {
        public:
            /// <summary>Keeps the error when .NET would meet it before any kept so far.</summary>
            /// <param name="order">Where in the text the parser meets the error.</param>
            /// <param name="offset">Where in the text the parser reports the error, which gives its line.</param>
            void Add(std::size_t order, std::size_t offset, std::string_view description)
            {
                if (!_hasError || order < _order)
                {
                    _hasError = true;
                    _order = order;
                    _offset = offset;
                    _description = description;
                }
            }

            void Add(std::size_t offset, std::string_view description)
            {
                Add(offset, offset, description);
            }

            bool HasError() const
            {
                return _hasError;
            }

            std::size_t GetOffset() const
            {
                return _offset;
            }

            const std::string& GetDescription() const
            {
                return _description;
            }

        private:
            bool _hasError = false;
            std::size_t _order = 0;
            std::size_t _offset = 0;
            std::string _description;
        };

        bool IsXmlWhiteSpace(char character)
        {
            return character == ' ' || character == '\t' || character == '\n' || character == '\r';
        }

        bool IsXmlCodePoint(std::uint32_t codePoint)
        {
            return codePoint == 0x9 || codePoint == 0xA || codePoint == 0xD ||
                   (codePoint >= 0x20 && codePoint <= 0xD7FF) || (codePoint >= 0xE000 && codePoint <= 0xFFFD) ||
                   (codePoint >= 0x10000 && codePoint <= 0x10FFFF);
        }

        /// <summary>
        ///     Reads the code point that starts at the offset, and its length in bytes. A sequence that is not well formed
        ///     reads as U+FFFD one byte long, since the whole-text scan refuses it at its own offset first.
        /// </summary>
        std::uint32_t DecodeAt(std::string_view text, std::size_t offset, std::size_t& length)
        {
            unsigned char lead = static_cast<unsigned char>(text[offset]);
            std::size_t count = lead < 0x80 ? 1 : lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 0;

            if (count == 0 || offset + count > text.size() ||
                Porting::FindIllFormedUtf8(text.substr(offset, count)) != count)
            {
                length = 1;
                return 0xFFFD;
            }

            std::uint32_t codePoint = count == 1 ? lead : count == 2 ? lead & 0x1Fu : count == 3 ? lead & 0x0Fu : lead & 0x07u;

            for (std::size_t index = 1; index < count; index++)
            {
                codePoint = (codePoint << 6) | (static_cast<unsigned char>(text[offset + index]) & 0x3Fu);
            }

            length = count;
            return codePoint;
        }

        /// <summary>
        ///     The offset of the first character no XML document can hold: a byte that is not part of well formed UTF-8, a
        ///     control character other than tab, line feed and carriage return, a surrogate, U+FFFE or U+FFFF. The text's
        ///     length when there is none.
        /// </summary>
        std::size_t FindInvalidCharacter(std::string_view text)
        {
            std::size_t illFormed = Porting::FindIllFormedUtf8(text);
            std::size_t offset = 0;

            while (offset < illFormed)
            {
                std::size_t length = 0;

                if (!IsXmlCodePoint(DecodeAt(text, offset, length)))
                {
                    return offset;
                }

                offset += length;
            }

            return illFormed;
        }

        /// <summary>
        ///     The names .NET's parser reads: with no colon, qualified by one prefix, or a plain XML name. A document type
        ///     reads a qualified name that may also start with a colon.
        /// </summary>
        enum class NameRule
        {
            NoColon,
            Qualified,
            Plain,
            DtdQualified,
        };

        /// <summary>
        ///     The offset within the name of the first character that keeps it from being a name .NET's parser takes under
        ///     the rule, each part made of XmlConvert's name characters. NoOffset for a name that passes.
        /// </summary>
        std::size_t FindBadName(std::string_view name, NameRule rule)
        {
            if (name.empty())
            {
                return 0;
            }

            bool atStart = true;
            bool colonSeen = false;
            std::size_t offset = 0;

            while (offset < name.size())
            {
                std::size_t length = 0;
                std::uint32_t codePoint = DecodeAt(name, offset, length);

                if (codePoint == ':' && (rule == NameRule::Plain || (rule == NameRule::DtdQualified && offset == 0)))
                {
                    atStart = false;
                    offset += length;
                    continue;
                }

                if (codePoint == ':')
                {
                    if (rule == NameRule::NoColon || atStart || colonSeen)
                    {
                        return offset;
                    }

                    colonSeen = true;
                    atStart = true;
                    offset += length;
                    continue;
                }

                // .NET's parser takes no character above U+FFFF in a name.
                bool isNameCharacter = codePoint <= 0xFFFF &&
                                       (atStart ? Porting::IsStartNCNameChar(static_cast<char16_t>(codePoint))
                                                : Porting::IsNCNameChar(static_cast<char16_t>(codePoint)));

                if (!isNameCharacter)
                {
                    return offset;
                }

                atStart = false;
                offset += length;
            }

            return atStart ? name.size() - 1 : NoOffset;
        }

        std::string_view PrefixOf(std::string_view qualifiedName)
        {
            std::size_t colon = qualifiedName.find(':');
            return colon == std::string_view::npos ? std::string_view() : qualifiedName.substr(0, colon);
        }

        std::string_view LocalNameOf(std::string_view qualifiedName)
        {
            std::size_t colon = qualifiedName.find(':');
            return colon == std::string_view::npos ? qualifiedName : qualifiedName.substr(colon + 1);
        }

        bool IsNamespaceDeclarationName(std::string_view qualifiedName)
        {
            return qualifiedName == "xmlns" || PrefixOf(qualifiedName) == "xmlns";
        }

        /// <summary>
        ///     The namespace a prefix stands for on an element, from the nearest declaration on it or its ancestors, then
        ///     the two prefixes XML binds itself. The empty prefix stands for the default namespace, empty for none. No value
        ///     for a prefix nothing declares.
        /// </summary>
        std::optional<std::string_view> NamespaceOfPrefixInScope(pugi::xml_node element, std::string_view prefix)
        {
            for (pugi::xml_node scope = element; scope.type() == pugi::node_element; scope = scope.parent())
            {
                for (pugi::xml_attribute attribute : scope.attributes())
                {
                    std::string_view name = attribute.name();

                    if (prefix.empty() ? name == "xmlns" : PrefixOf(name) == "xmlns" && LocalNameOf(name) == prefix)
                    {
                        return std::string_view(attribute.value());
                    }
                }
            }

            if (prefix.empty())
            {
                return std::string_view();
            }

            if (prefix == "xml")
            {
                return XmlNamespaceName;
            }

            if (prefix == "xmlns")
            {
                return XmlnsNamespaceName;
            }

            return std::nullopt;
        }

        /// <summary>A general entity a document type declares, and where its literal value stands in the text.</summary>
        struct EntityDeclaration
        {
            std::string_view Name;
            std::size_t ValueStart = 0;
            std::size_t ValueEnd = 0;
            bool IsExternal = false;
        };

        /// <summary>
        ///     Reads the reference that starts at the ampersand. Returns the offset just past it, or NoOffset when it is not
        ///     a character reference naming a character XML can carry nor an entity reference by a name. The name of an entity
        ///     reference is given back, and is empty for a character reference.
        /// </summary>
        std::size_t ReadReference(std::string_view text, std::size_t index, std::size_t end, std::string_view& name)
        {
            std::size_t cursor = index + 1;
            name = std::string_view();

            if (cursor < end && text[cursor] == '#')
            {
                cursor++;
                bool isHexadecimal = cursor < end && text[cursor] == 'x';

                if (isHexadecimal)
                {
                    cursor++;
                }

                std::size_t digitsStart = cursor;
                std::uint32_t value = 0;

                while (cursor < end)
                {
                    char character = text[cursor];
                    std::uint32_t digit;

                    if (character >= '0' && character <= '9')
                    {
                        digit = static_cast<std::uint32_t>(character - '0');
                    }
                    else if (isHexadecimal && character >= 'a' && character <= 'f')
                    {
                        digit = static_cast<std::uint32_t>(character - 'a' + 10);
                    }
                    else if (isHexadecimal && character >= 'A' && character <= 'F')
                    {
                        digit = static_cast<std::uint32_t>(character - 'A' + 10);
                    }
                    else
                    {
                        break;
                    }

                    value = (std::min)(value * (isHexadecimal ? 16u : 10u) + digit, 0x110000u);
                    cursor++;
                }

                if (cursor == digitsStart || cursor >= end || text[cursor] != ';' || !IsXmlCodePoint(value))
                {
                    return NoOffset;
                }

                return cursor + 1;
            }

            while (cursor < end && text[cursor] != ';' && !IsXmlWhiteSpace(text[cursor]) && text[cursor] != '&' &&
                   text[cursor] != '<' && text[cursor] != '"' && text[cursor] != '\'')
            {
                cursor++;
            }

            if (cursor >= end || text[cursor] != ';')
            {
                return NoOffset;
            }

            name = text.substr(index + 1, cursor - index - 1);
            return FindBadName(name, NameRule::Plain) == NoOffset ? cursor + 1 : NoOffset;
        }

        bool IsPredefinedEntity(std::string_view name)
        {
            return name == "lt" || name == "gt" || name == "amp" || name == "apos" || name == "quot";
        }

        const EntityDeclaration* FindEntity(const std::vector<EntityDeclaration>& entities, std::string_view name)
        {
            for (const EntityDeclaration& entity : entities)
            {
                if (entity.Name == name)
                {
                    return &entity;
                }
            }

            return nullptr;
        }

        /// <summary>
        ///     The offset of the opening marker of the document type whose name pugixml found at the given offset, past the
        ///     white space after the marker.
        /// </summary>
        std::size_t DocumentTypeStart(std::string_view text, std::size_t nameOffset)
        {
            std::size_t start = nameOffset;

            while (start > 0 && IsXmlWhiteSpace(text[start - 1]))
            {
                start--;
            }

            constexpr std::size_t MarkerLength = 9;
            return start >= MarkerLength && text.substr(start - MarkerLength, MarkerLength) == "<!DOCTYPE"
                       ? start - MarkerLength
                       : text.rfind("<!DOCTYPE", nameOffset);
        }

        /// <summary>
        ///     Reads a document type declaration from its opening marker as .NET's parser does, finding the offset of the
        ///     first thing in it that the grammar of XML 1.0 refuses, and the general entities its internal subset declares.
        /// </summary>
        class DocumentTypeChecker
        {
        public:
            DocumentTypeChecker(std::string_view text, std::size_t start)
                : _text(text), _position(start)
            {
            }

            /// <returns>The offset of the first error, or NoOffset for a declaration that passes.</returns>
            std::size_t Check()
            {
                _position += std::strlen("<!DOCTYPE");

                if (RequireWhiteSpace() && ReadName(NameRule::DtdQualified) && ReadAfterName())
                {
                    return NoOffset;
                }

                return _error;
            }

            const std::vector<EntityDeclaration>& GetEntities() const
            {
                return _entities;
            }

            /// <summary>The offset of the last processing instruction the internal subset holds, or NoOffset.</summary>
            std::size_t GetLastProcessingInstruction() const
            {
                return _lastProcessingInstruction;
            }

        private:
            bool Fail(std::size_t offset)
            {
                _error = (std::min)(offset, _text.size());
                return false;
            }

            bool AtEnd() const
            {
                return _position >= _text.size();
            }

            bool IsAt(char character) const
            {
                return !AtEnd() && _text[_position] == character;
            }

            bool StartsWith(std::string_view token) const
            {
                return !AtEnd() && _text.substr(_position, token.size()) == token;
            }

            bool SkipWhiteSpace()
            {
                std::size_t start = _position;

                while (!AtEnd() && IsXmlWhiteSpace(_text[_position]))
                {
                    _position++;
                }

                return _position > start;
            }

            bool RequireWhiteSpace()
            {
                return SkipWhiteSpace() || Fail(_position);
            }

            bool Expect(char character)
            {
                if (IsAt(character))
                {
                    _position++;
                    return true;
                }

                return Fail(_position);
            }

            bool ReadName(NameRule rule, std::string_view* name = nullptr)
            {
                std::size_t start = _position;

                while (!AtEnd())
                {
                    std::size_t length = 0;
                    std::uint32_t codePoint = DecodeAt(_text, _position, length);
                    bool isNameCharacter =
                        codePoint == ':' ||
                        (codePoint <= 0xFFFF && (_position == start
                                                     ? Porting::IsStartNCNameChar(static_cast<char16_t>(codePoint))
                                                     : Porting::IsNCNameChar(static_cast<char16_t>(codePoint))));

                    if (!isNameCharacter)
                    {
                        break;
                    }

                    _position += length;
                }

                if (_position == start)
                {
                    return Fail(start);
                }

                std::string_view read = _text.substr(start, _position - start);
                std::size_t badOffset = FindBadName(read, rule);

                if (badOffset != NoOffset)
                {
                    return Fail(start + badOffset);
                }

                if (name != nullptr)
                {
                    *name = read;
                }

                return true;
            }

            bool ReadNameToken()
            {
                std::size_t start = _position;

                while (!AtEnd())
                {
                    std::size_t length = 0;
                    std::uint32_t codePoint = DecodeAt(_text, _position, length);

                    if (codePoint != ':' &&
                        (codePoint > 0xFFFF || !Porting::IsNCNameChar(static_cast<char16_t>(codePoint))))
                    {
                        break;
                    }

                    _position += length;
                }

                return _position > start || Fail(start);
            }

            bool ReadLiteral(std::size_t* valueStart = nullptr, std::size_t* valueEnd = nullptr)
            {
                if (!IsAt('"') && !IsAt('\''))
                {
                    return Fail(_position);
                }

                char quote = _text[_position];
                std::size_t start = _position + 1;
                std::size_t close = _text.find(quote, start);

                if (close == std::string_view::npos)
                {
                    return Fail(_text.size());
                }

                _position = close + 1;

                if (valueStart != nullptr)
                {
                    *valueStart = start;
                    *valueEnd = close;
                }

                return true;
            }

            bool ReadAfterName()
            {
                bool hasWhiteSpace = SkipWhiteSpace();

                if (hasWhiteSpace && (StartsWith("SYSTEM") || StartsWith("PUBLIC")))
                {
                    if (!ReadExternalId(false))
                    {
                        return false;
                    }

                    SkipWhiteSpace();
                }

                if (IsAt('['))
                {
                    _position++;

                    if (!ReadInternalSubset())
                    {
                        return false;
                    }

                    _position++;
                    SkipWhiteSpace();
                }

                return Expect('>');
            }

            /// <summary>
            ///     Reads a system identifier, which may not name a fragment, or a public identifier, made of the characters XML
            ///     allows in one, and a system identifier, which a notation may leave out. .NET takes the system identifier
            ///     after a public one with no white space between them, and lets it name a fragment.
            /// </summary>
            bool ReadExternalId(bool allowsPublicAlone)
            {
                if (StartsWith("SYSTEM"))
                {
                    _position += std::strlen("SYSTEM");
                    return RequireWhiteSpace() && ReadSystemLiteral();
                }

                if (StartsWith("PUBLIC"))
                {
                    _position += std::strlen("PUBLIC");
                    std::size_t start = 0;
                    std::size_t end = 0;

                    if (!RequireWhiteSpace() || !ReadLiteral(&start, &end))
                    {
                        return false;
                    }

                    for (std::size_t index = start; index < end; index++)
                    {
                        char character = _text[index];
                        bool isPublicIdCharacter = (character >= 'a' && character <= 'z') ||
                                                   (character >= 'A' && character <= 'Z') ||
                                                   (character >= '0' && character <= '9') ||
                                                   std::string_view(" \r\n-'()+,./:=?;!*#@$_%").find(character) !=
                                                       std::string_view::npos;

                        if (!isPublicIdCharacter)
                        {
                            return Fail(index);
                        }
                    }

                    std::size_t afterPublic = _position;
                    SkipWhiteSpace();

                    // A notation may give a public identifier alone.
                    if (allowsPublicAlone && !IsAt('"') && !IsAt('\''))
                    {
                        _position = afterPublic;
                        return true;
                    }

                    return ReadLiteral();
                }

                return Fail(_position);
            }

            bool ReadSystemLiteral()
            {
                std::size_t start = 0;
                std::size_t end = 0;

                if (!ReadLiteral(&start, &end))
                {
                    return false;
                }

                return _text.substr(start, end - start).find('#') == std::string_view::npos || Fail(start);
            }

            bool ReadInternalSubset()
            {
                while (true)
                {
                    SkipWhiteSpace();

                    if (AtEnd())
                    {
                        return Fail(_text.size());
                    }

                    if (IsAt(']'))
                    {
                        return true;
                    }

                    bool isRead;

                    if (StartsWith("<!--"))
                    {
                        isRead = ReadComment();
                    }
                    else if (StartsWith("<?"))
                    {
                        isRead = ReadProcessingInstruction();
                    }
                    else if (StartsWith("<!ENTITY"))
                    {
                        isRead = ReadEntityDeclaration();
                    }
                    else if (StartsWith("<!ATTLIST"))
                    {
                        isRead = ReadAttributeListDeclaration();
                    }
                    else if (StartsWith("<!ELEMENT"))
                    {
                        isRead = ReadElementDeclaration();
                    }
                    else if (StartsWith("<!NOTATION"))
                    {
                        isRead = ReadNotationDeclaration();
                    }
                    else if (IsAt('%'))
                    {
                        _position++;
                        std::string_view name;
                        isRead = ReadName(NameRule::Plain, &name) && Expect(';') && CheckParameterEntity(name);
                    }
                    else
                    {
                        isRead = Fail(_position);
                    }

                    if (!isRead)
                    {
                        return false;
                    }
                }
            }

            bool ReadComment()
            {
                std::size_t start = _position + std::strlen("<!--");
                std::size_t end = _text.find("-->", start);
                std::size_t searchEnd = end == std::string_view::npos ? _text.size() : end;
                std::size_t hyphens = _text.substr(start, searchEnd - start).find("--");

                if (hyphens != std::string_view::npos)
                {
                    return Fail(start + hyphens);
                }

                if (end == std::string_view::npos)
                {
                    return Fail(_text.size());
                }

                if (end > start && _text[end - 1] == '-')
                {
                    return Fail(end - 1);
                }

                _position = end + std::strlen("-->");
                return true;
            }

            bool ReadProcessingInstruction()
            {
                _lastProcessingInstruction = _position;
                _position += std::strlen("<?");
                std::size_t start = _position;
                std::string_view target;

                if (!ReadName(NameRule::NoColon, &target))
                {
                    return false;
                }

                if (Porting::EqualsOrdinalIgnoreCase(target, "xml"))
                {
                    return Fail(start);
                }

                std::size_t end = _text.find("?>", _position);

                if (end == std::string_view::npos)
                {
                    return Fail(_text.size());
                }

                if (end != _position && !IsXmlWhiteSpace(_text[_position]))
                {
                    return Fail(_position);
                }

                _position = end + std::strlen("?>");
                return true;
            }

            bool ReadEntityDeclaration()
            {
                _position += std::strlen("<!ENTITY");

                if (!RequireWhiteSpace())
                {
                    return false;
                }

                bool isParameter = IsAt('%');

                if (isParameter)
                {
                    _position++;

                    if (!RequireWhiteSpace())
                    {
                        return false;
                    }
                }

                EntityDeclaration entity;

                if (!ReadName(NameRule::Plain, &entity.Name) || !RequireWhiteSpace())
                {
                    return false;
                }

                if (IsAt('"') || IsAt('\''))
                {
                    if (!ReadLiteral(&entity.ValueStart, &entity.ValueEnd) ||
                        !CheckEntityValue(entity.ValueStart, entity.ValueEnd))
                    {
                        return false;
                    }
                }
                else
                {
                    if (!ReadExternalId(false))
                    {
                        return false;
                    }

                    entity.IsExternal = true;
                    std::size_t afterId = _position;

                    if (!isParameter && SkipWhiteSpace() && StartsWith("NDATA"))
                    {
                        _position += std::strlen("NDATA");

                        if (!RequireWhiteSpace() || !ReadName(NameRule::Plain))
                        {
                            return false;
                        }
                    }
                    else
                    {
                        _position = afterId;
                    }
                }

                SkipWhiteSpace();

                if (!Expect('>'))
                {
                    return false;
                }

                if (!isParameter)
                {
                    _entities.push_back(entity);
                }
                else
                {
                    _parameterEntities.push_back(entity);
                }

                return true;
            }

            /// <summary>
            ///     Refuses a reference in the internal subset to a parameter entity it declares whose value is not markup, at
            ///     the value's first character that is not white space. One it does not declare is taken as it stands.
            /// </summary>
            bool CheckParameterEntity(std::string_view name)
            {
                const EntityDeclaration* entity = FindEntity(_parameterEntities, name);

                if (entity == nullptr || entity->IsExternal)
                {
                    return true;
                }

                std::size_t first = entity->ValueStart;

                while (first < entity->ValueEnd && IsXmlWhiteSpace(_text[first]))
                {
                    first++;
                }

                return first == entity->ValueEnd || _text[first] == '<' || Fail(first);
            }

            /// <summary>
            ///     Refuses a parameter entity reference inside a declaration, which the internal subset does not allow, and a
            ///     reference that is not well formed.
            /// </summary>
            bool CheckEntityValue(std::size_t start, std::size_t end)
            {
                for (std::size_t index = start; index < end; index++)
                {
                    if (_text[index] == '%')
                    {
                        return Fail(index);
                    }

                    if (_text[index] == '&')
                    {
                        std::string_view name;
                        std::size_t after = ReadReference(_text, index, end, name);

                        if (after == NoOffset)
                        {
                            return Fail(index + 1);
                        }

                        index = after - 1;
                    }
                }

                return true;
            }

            bool ReadAttributeListDeclaration()
            {
                _position += std::strlen("<!ATTLIST");

                if (!RequireWhiteSpace() || !ReadName(NameRule::DtdQualified))
                {
                    return false;
                }

                while (true)
                {
                    bool hasWhiteSpace = SkipWhiteSpace();

                    if (IsAt('>'))
                    {
                        _position++;
                        return true;
                    }

                    if (!hasWhiteSpace)
                    {
                        return Fail(_position);
                    }

                    if (!ReadName(NameRule::DtdQualified) || !RequireWhiteSpace() || !ReadAttributeType() || !RequireWhiteSpace() ||
                        !ReadDefaultDeclaration())
                    {
                        return false;
                    }
                }
            }

            bool ReadAttributeType()
            {
                static constexpr std::string_view Types[] = {
                    "CDATA", "IDREFS", "IDREF", "ID", "ENTITY", "ENTITIES", "NMTOKENS", "NMTOKEN",
                };

                for (std::string_view type : Types)
                {
                    if (StartsWith(type))
                    {
                        _position += type.size();
                        return true;
                    }
                }

                if (StartsWith("NOTATION"))
                {
                    _position += std::strlen("NOTATION");
                    return RequireWhiteSpace() && ReadEnumeration(true);
                }

                return ReadEnumeration(false);
            }

            bool ReadEnumeration(bool ofNames)
            {
                if (!Expect('('))
                {
                    return false;
                }

                while (true)
                {
                    SkipWhiteSpace();

                    if (!(ofNames ? ReadName(NameRule::Plain) : ReadNameToken()))
                    {
                        return false;
                    }

                    SkipWhiteSpace();

                    if (IsAt(')'))
                    {
                        _position++;
                        return true;
                    }

                    if (!Expect('|'))
                    {
                        return false;
                    }
                }
            }

            bool ReadDefaultDeclaration()
            {
                if (StartsWith("#REQUIRED"))
                {
                    _position += std::strlen("#REQUIRED");
                    return true;
                }

                if (StartsWith("#IMPLIED"))
                {
                    _position += std::strlen("#IMPLIED");
                    return true;
                }

                if (StartsWith("#FIXED"))
                {
                    _position += std::strlen("#FIXED");

                    if (!RequireWhiteSpace())
                    {
                        return false;
                    }
                }

                std::size_t start = 0;
                std::size_t end = 0;

                if (!ReadLiteral(&start, &end))
                {
                    return false;
                }

                for (std::size_t index = start; index < end; index++)
                {
                    if (_text[index] == '<')
                    {
                        return Fail(index);
                    }

                    if (_text[index] == '&')
                    {
                        std::string_view name;
                        std::size_t after = ReadReference(_text, index, end, name);

                        if (after == NoOffset ||
                            (!name.empty() && !IsPredefinedEntity(name) && FindEntity(_entities, name) == nullptr))
                        {
                            return Fail(index + 1);
                        }

                        index = after - 1;
                    }
                }

                return true;
            }

            bool ReadElementDeclaration()
            {
                _position += std::strlen("<!ELEMENT");

                if (!RequireWhiteSpace() || !ReadName(NameRule::DtdQualified) || !RequireWhiteSpace())
                {
                    return false;
                }

                if (StartsWith("EMPTY"))
                {
                    _position += std::strlen("EMPTY");
                }
                else if (StartsWith("ANY"))
                {
                    _position += std::strlen("ANY");
                }
                else if (!ReadContentModel())
                {
                    return false;
                }

                SkipWhiteSpace();
                return Expect('>');
            }

            bool ReadContentModel()
            {
                if (!Expect('('))
                {
                    return false;
                }

                SkipWhiteSpace();

                if (!StartsWith("#PCDATA"))
                {
                    return ReadGroupAfterOpening();
                }

                _position += std::strlen("#PCDATA");
                bool hasNames = false;

                while (true)
                {
                    SkipWhiteSpace();

                    if (IsAt(')'))
                    {
                        _position++;

                        if (IsAt('*'))
                        {
                            _position++;
                            return true;
                        }

                        return !hasNames || Fail(_position);
                    }

                    if (!Expect('|'))
                    {
                        return false;
                    }

                    SkipWhiteSpace();

                    if (!ReadName(NameRule::DtdQualified))
                    {
                        return false;
                    }

                    hasNames = true;
                }
            }

            bool ReadGroupAfterOpening()
            {
                char separator = 0;

                while (true)
                {
                    if (IsAt('('))
                    {
                        _position++;
                        SkipWhiteSpace();

                        if (!ReadGroupAfterOpening())
                        {
                            return false;
                        }
                    }
                    else
                    {
                        if (!ReadName(NameRule::DtdQualified))
                        {
                            return false;
                        }

                        ReadModifier();
                    }

                    SkipWhiteSpace();

                    if (AtEnd())
                    {
                        return Fail(_text.size());
                    }

                    char next = _text[_position];

                    if (next == ')')
                    {
                        _position++;
                        ReadModifier();
                        return true;
                    }

                    if ((next != '|' && next != ',') || (separator != 0 && next != separator))
                    {
                        return Fail(_position);
                    }

                    separator = next;
                    _position++;
                    SkipWhiteSpace();
                }
            }

            void ReadModifier()
            {
                if (IsAt('?') || IsAt('*') || IsAt('+'))
                {
                    _position++;
                }
            }

            bool ReadNotationDeclaration()
            {
                _position += std::strlen("<!NOTATION");

                if (!RequireWhiteSpace() || !ReadName(NameRule::Plain) || !RequireWhiteSpace() || !ReadExternalId(true))
                {
                    return false;
                }

                SkipWhiteSpace();
                return Expect('>');
            }

            std::string_view _text;
            std::size_t _position;
            std::size_t _error = NoOffset;
            std::size_t _lastProcessingInstruction = NoOffset;
            std::vector<EntityDeclaration> _entities;
            std::vector<EntityDeclaration> _parameterEntities;
        };

        /// <summary>
        ///     Reads the XML declaration that opens the text as .NET's parser does: a version starting 1.0, then an encoding,
        ///     then standalone yes or no, each optional but the version, separated by white space. A value holds no tab, line
        ///     break, quote, less-than or greater-than sign, ampersand, nor character above U+FFFF. Returns the offset of the
        ///     first error, or NoOffset.
        /// </summary>
        std::size_t CheckDeclarationText(std::string_view text)
        {
            std::size_t position = std::strlen("<?xml");
            int index = 0;

            while (true)
            {
                std::size_t beforeWhiteSpace = position;

                while (position < text.size() && IsXmlWhiteSpace(text[position]))
                {
                    position++;
                }

                if (text.substr(position, 2) == "?>")
                {
                    return index == 0 ? position : NoOffset;
                }

                if (position >= text.size())
                {
                    return text.size();
                }

                if (position == beforeWhiteSpace)
                {
                    return position;
                }

                std::size_t nameStart = position;

                while (position < text.size() && ((text[position] >= 'a' && text[position] <= 'z') ||
                                                   (text[position] >= 'A' && text[position] <= 'Z')))
                {
                    position++;
                }

                std::string_view name = text.substr(nameStart, position - nameStart);
                int nextIndex = name == "version" && index == 0                    ? 1
                                : name == "encoding" && index == 1                 ? 2
                                : name == "standalone" && (index == 1 || index == 2) ? 3
                                                                                   : 0;

                if (nextIndex == 0)
                {
                    return nameStart;
                }

                while (position < text.size() && IsXmlWhiteSpace(text[position]))
                {
                    position++;
                }

                if (position >= text.size() || text[position] != '=')
                {
                    return (std::min)(position, text.size());
                }

                position++;

                while (position < text.size() && IsXmlWhiteSpace(text[position]))
                {
                    position++;
                }

                if (position >= text.size() || (text[position] != '"' && text[position] != '\''))
                {
                    return (std::min)(position, text.size());
                }

                char quote = text[position];
                std::size_t valueStart = position + 1;
                position = valueStart;

                while (position < text.size() && text[position] != quote)
                {
                    // A character above U+FFFF, which .NET holds as two code units, is refused as well.
                    if (std::string_view("\t\n\r\"'<>&").find(text[position]) != std::string_view::npos ||
                        static_cast<unsigned char>(text[position]) >= 0xF0)
                    {
                        return position;
                    }

                    position++;
                }

                if (position >= text.size())
                {
                    return text.size();
                }

                std::string_view value = text.substr(valueStart, position - valueStart);
                position++;

                // .NET compares the first three characters of the version alone.
                if (nextIndex == 1 && value.substr(0, 3) != "1.0")
                {
                    return valueStart;
                }

                if (nextIndex == 3 && value != "yes" && value != "no")
                {
                    return valueStart - 1;
                }

                index = nextIndex;
            }
        }

        /// <summary>Refuses what .NET's parser refuses beyond what pugixml does, keeping each refusal in the earliest error.</summary>
        class DocumentChecks
        {
        public:
            DocumentChecks(std::string_view text, const char* buffer, EarliestError& error)
                : _text(text), _buffer(buffer), _error(error)
            {
            }

            void CheckDocument(const pugi::xml_document& document)
            {
                bool rootSeen = false;
                bool documentTypeSeen = false;

                for (pugi::xml_node node : document.children())
                {
                    switch (node.type())
                    {
                    case pugi::node_element:
                        if (rootSeen)
                        {
                            _error.Add(OffsetOf(node.name()), "Multiple root elements");
                        }

                        rootSeen = true;
                        CheckElement(node);
                        break;
                    case pugi::node_pcdata:
                        CheckRootText(node);
                        break;
                    case pugi::node_cdata:
                        _error.Add(OffsetOf(node.value()) - std::strlen("<![CDATA["), "CDATA section at the root level");
                        break;
                    case pugi::node_doctype:
                        CheckDocumentType(node, rootSeen || documentTypeSeen);
                        documentTypeSeen = true;
                        break;
                    case pugi::node_declaration:
                        CheckDeclaration(node);
                        break;
                    case pugi::node_pi:
                        CheckProcessingInstruction(node);
                        break;
                    case pugi::node_comment:
                        CheckComment(node);
                        break;
                    default:
                        break;
                    }
                }
            }

        private:
            std::size_t OffsetOf(const char* pointer) const
            {
                return static_cast<std::size_t>(pointer - _buffer);
            }

            bool IsInText(const char* pointer) const
            {
                return pointer >= _buffer && pointer <= _buffer + _text.size();
            }

            /// <summary>
            ///     The offset of the closing quote of an attribute's value, or the text's end when the text never closes it.
            ///     The offset its value starts at when pugixml kept no value.
            /// </summary>
            std::size_t ValueClose(pugi::xml_attribute attribute) const
            {
                if (!IsInText(attribute.value()))
                {
                    return OffsetOf(attribute.name()) + std::strlen(attribute.name());
                }

                std::size_t start = OffsetOf(attribute.value());

                if (start == 0 || (_text[start - 1] != '"' && _text[start - 1] != '\''))
                {
                    return start;
                }

                std::size_t close = _text.find(_text[start - 1], start);
                return close == std::string_view::npos ? _text.size() : close;
            }

            /// <summary>The offset of the closing bracket of an element's start tag, or the text's end.</summary>
            std::size_t StartTagEnd(pugi::xml_node element) const
            {
                std::size_t searchFrom = OffsetOf(element.name()) + std::strlen(element.name());

                for (pugi::xml_attribute attribute : element.attributes())
                {
                    searchFrom = ValueClose(attribute);
                }

                std::size_t end = _text.find('>', searchFrom);
                return end == std::string_view::npos ? _text.size() : end;
            }

            void CheckName(std::string_view name, std::size_t offset, NameRule rule)
            {
                std::size_t badOffset = FindBadName(name, rule);

                if (badOffset != NoOffset)
                {
                    _error.Add(offset + badOffset, "Invalid character in a name");
                }
            }

            /// <summary>
            ///     Refuses a document type declaration after the root element or after another, and otherwise reads it, keeping
            ///     the entities it declares, which a reference after it may name.
            /// </summary>
            void CheckDocumentType(pugi::xml_node documentType, bool isMisplaced)
            {
                std::size_t start = DocumentTypeStart(_text, OffsetOf(documentType.value()));

                if (isMisplaced)
                {
                    _error.Add(start, "Unexpected document type declaration");
                    return;
                }

                DocumentTypeChecker checker(_text, start);
                std::size_t errorOffset = checker.Check();

                if (errorOffset != NoOffset)
                {
                    _error.Add(errorOffset, "Error parsing document type declaration");
                }

                _entities = checker.GetEntities();
            }

            /// <summary>
            ///     Refuses the first reference between the offsets that is not well formed, names no entity, or names one
            ///     whose value .NET's parser refuses where the reference stands. A value is refused at its own offset.
            /// </summary>
            void CheckReferences(std::size_t start, std::size_t end, bool isInAttribute)
            {
                for (std::size_t index = start; index < end; index++)
                {
                    if (_text[index] != '&')
                    {
                        continue;
                    }

                    std::string_view name;
                    std::size_t after = ReadReference(_text, index, end, name);
                    const EntityDeclaration* entity = name.empty() ? nullptr : FindEntity(_entities, name);

                    if (after == NoOffset || (!name.empty() && !IsPredefinedEntity(name) && entity == nullptr) ||
                        (entity != nullptr && entity->IsExternal && isInAttribute))
                    {
                        _error.Add(index + 1, "Reference to an undeclared entity or an invalid character");
                        return;
                    }

                    if (entity != nullptr && !entity->IsExternal)
                    {
                        std::size_t refused = RefusedInEntityValue(*entity, isInAttribute);

                        if (refused != NoOffset)
                        {
                            _error.Add(index, refused, "Entity value not allowed where it is referenced");
                            return;
                        }
                    }

                    index = after - 1;
                }
            }

            /// <summary>
            ///     The offset of what in an entity's value its reference cannot carry: a less-than sign in an attribute, and in
            ///     content markup that is not the start of an element, an end tag, a comment, a section or a processing
            ///     instruction other than an XML declaration, as well as a reference in the value to an entity that is not
            ///     declared, or that is being expanded already. NoOffset when there is none.
            /// </summary>
            std::size_t RefusedInEntityValue(const EntityDeclaration& entity, bool isInAttribute,
                                             std::vector<const EntityDeclaration*> expanding = {}) const
            {
                expanding.push_back(&entity);

                for (std::size_t index = entity.ValueStart; index < entity.ValueEnd; index++)
                {
                    if (_text[index] == '&')
                    {
                        std::string_view name;
                        std::size_t after = ReadReference(_text, index, entity.ValueEnd, name);

                        if (after == NoOffset || name.empty() || IsPredefinedEntity(name))
                        {
                            continue;
                        }

                        const EntityDeclaration* referenced = FindEntity(_entities, name);

                        if (referenced == nullptr ||
                            std::find(expanding.begin(), expanding.end(), referenced) != expanding.end() ||
                            (referenced->IsExternal && isInAttribute))
                        {
                            return index + 1;
                        }

                        if (!referenced->IsExternal)
                        {
                            std::size_t refused = RefusedInEntityValue(*referenced, isInAttribute, expanding);

                            if (refused != NoOffset)
                            {
                                return refused;
                            }
                        }

                        index = after - 1;
                        continue;
                    }

                    if (!isInAttribute && _text.substr(index, 3) == "]]>" && index + 3 <= entity.ValueEnd)
                    {
                        return index;
                    }

                    if (_text[index] != '<')
                    {
                        continue;
                    }

                    if (isInAttribute || index + 1 >= entity.ValueEnd)
                    {
                        return index;
                    }

                    char next = _text[index + 1];
                    std::size_t length = 0;
                    std::uint32_t codePoint = DecodeAt(_text, index + 1, length);
                    bool startsName = codePoint <= 0xFFFF && Porting::IsStartNCNameChar(static_cast<char16_t>(codePoint));
                    bool isDeclaration =
                        next == '?' && index + 5 <= entity.ValueEnd &&
                        Porting::EqualsOrdinalIgnoreCase(_text.substr(index + 2, 3), "xml") &&
                        (index + 5 == entity.ValueEnd || IsXmlWhiteSpace(_text[index + 5]) || _text[index + 5] == '?');

                    if (isDeclaration || (next != '/' && next != '!' && next != '?' && !startsName))
                    {
                        return index;
                    }
                }

                return NoOffset;
            }

            void CheckDeclaration(pugi::xml_node declaration)
            {
                std::size_t offset = OffsetOf(declaration.name());

                if (std::string_view(declaration.name()) != "xml")
                {
                    _error.Add(offset, "Invalid processing instruction name");
                    return;
                }

                // The declaration is the first thing in the text when there is one.
                if (offset != 2)
                {
                    _error.Add(offset, "Unexpected XML declaration");
                    return;
                }

                // Port only: what the declaration holds is read from the text by CheckDeclarationText.
            }

            void CheckProcessingInstruction(pugi::xml_node instruction)
            {
                CheckName(instruction.name(), OffsetOf(instruction.name()), NameRule::NoColon);
            }

            void CheckComment(pugi::xml_node comment)
            {
                if (!IsInText(comment.value()))
                {
                    return;
                }

                std::size_t start = OffsetOf(comment.value());
                std::size_t end = _text.find("-->", start);

                // A comment the text never closes is refused at the end of the text, unless two hyphens stand in it
                // before then.
                end = end == std::string_view::npos ? _text.size() : end;
                std::size_t hyphens = _text.substr(start, end - start).find("--");

                if (hyphens != std::string_view::npos)
                {
                    _error.Add(start + hyphens, "Two hyphens in a row inside a comment");
                }
                else if (end > start && end < _text.size() && _text[end - 1] == '-')
                {
                    _error.Add(end - 1, "Comment ending with a hyphen");
                }
            }

            void CheckRootText(pugi::xml_node text)
            {
                std::size_t offset = OffsetOf(text.value());

                while (offset < _text.size() && IsXmlWhiteSpace(_text[offset]))
                {
                    offset++;
                }

                _error.Add(offset, "Text at the root level");
            }

            void CheckText(pugi::xml_node text)
            {
                std::size_t start = OffsetOf(text.value());
                std::size_t end = _text.find('<', start);
                end = end == std::string_view::npos ? _text.size() : end;
                std::size_t closing = _text.substr(start, end - start).find("]]>");

                if (closing != std::string_view::npos)
                {
                    _error.Add(start + closing, "CDATA closing marker in text");
                }

                CheckReferences(start, end, false);
            }

            void CheckAttribute(pugi::xml_attribute attribute)
            {
                std::size_t nameOffset = OffsetOf(attribute.name());

                if (nameOffset == 0 || !IsXmlWhiteSpace(_text[nameOffset - 1]))
                {
                    _error.Add(nameOffset, "Missing white space before an attribute");
                }

                CheckName(attribute.name(), nameOffset, NameRule::Qualified);

                if (!IsInText(attribute.value()))
                {
                    return;
                }

                std::size_t start = OffsetOf(attribute.value());
                std::size_t end = (std::max)(ValueClose(attribute), start);
                std::size_t lessThan = _text.substr(start, end - start).find('<');

                if (lessThan != std::string_view::npos)
                {
                    _error.Add(start + lessThan, "Less-than sign in an attribute value");
                }

                CheckReferences(start, end, true);

                std::string_view name = attribute.name();
                std::string_view value = attribute.value();

                if (IsNamespaceDeclarationName(name))
                {
                    std::string_view prefix = name == "xmlns" ? std::string_view() : LocalNameOf(name);
                    bool isReserved = prefix == "xmlns" || value == XmlnsNamespaceName ||
                                      (prefix == "xml") != (value == XmlNamespaceName) ||
                                      (!prefix.empty() && value.empty());

                    if (isReserved)
                    {
                        _error.Add(nameOffset, "Reserved or empty namespace declaration");
                    }
                }
                else if (name == "xml:space" && value != "default" && value != "preserve")
                {
                    _error.Add(nameOffset, "Invalid xml:space value");
                }
            }

            void CheckElement(pugi::xml_node element)
            {
                std::size_t nameOffset = OffsetOf(element.name());
                CheckName(element.name(), nameOffset, NameRule::Qualified);
                std::size_t tagEnd = StartTagEnd(element);

                for (pugi::xml_attribute attribute : element.attributes())
                {
                    CheckAttribute(attribute);
                }

                // .NET's parser resolves prefixes and compares names once it has read the whole start tag.
                std::string_view elementPrefix = PrefixOf(element.name());

                if (!NamespaceOfPrefixInScope(element, elementPrefix).has_value())
                {
                    _error.Add(tagEnd, nameOffset, "Undeclared namespace prefix");
                }

                for (pugi::xml_attribute attribute : element.attributes())
                {
                    std::string_view name = attribute.name();
                    std::size_t attributeOffset = OffsetOf(attribute.name());
                    std::string_view prefix = PrefixOf(name);
                    std::optional<std::string_view> namespaceName;

                    if (!IsNamespaceDeclarationName(name) && !prefix.empty())
                    {
                        namespaceName = NamespaceOfPrefixInScope(element, prefix);

                        if (!namespaceName.has_value())
                        {
                            _error.Add(tagEnd, attributeOffset, "Undeclared namespace prefix");
                        }
                    }

                    for (pugi::xml_attribute earlier = element.first_attribute(); earlier != attribute;
                         earlier = earlier.next_attribute())
                    {
                        std::string_view earlierName = earlier.name();
                        bool isDuplicate = earlierName == name;

                        if (!isDuplicate && namespaceName.has_value() && !IsNamespaceDeclarationName(earlierName) &&
                            !PrefixOf(earlierName).empty())
                        {
                            std::optional<std::string_view> earlierNamespace =
                                NamespaceOfPrefixInScope(element, PrefixOf(earlierName));
                            isDuplicate = earlierNamespace == namespaceName && LocalNameOf(earlierName) == LocalNameOf(name);
                        }

                        if (isDuplicate)
                        {
                            _error.Add(tagEnd, attributeOffset, "Duplicate attribute");
                            break;
                        }
                    }
                }

                for (pugi::xml_node child : element.children())
                {
                    switch (child.type())
                    {
                    case pugi::node_element:
                        CheckElement(child);
                        break;
                    case pugi::node_pcdata:
                        CheckText(child);
                        break;
                    case pugi::node_pi:
                        CheckProcessingInstruction(child);
                        break;
                    case pugi::node_comment:
                        CheckComment(child);
                        break;
                    default:
                        break;
                    }
                }
            }

            std::string_view _text;
            const char* _buffer;
            EarliestError& _error;
            std::vector<EntityDeclaration> _entities;
        };

        /// <summary>
        ///     Where .NET's parser reports the end of the text inside a comment, a CDATA section or a processing instruction
        ///     that the text never closes. It reads the text in turns, each starting where the last stopped, and stops a turn
        ///     early before a marker character or a carriage return that the text ends on before it can tell what follows.
        ///     A comment or a section is refused where the turn starts when fewer than three UTF-16 code units are left.
        /// </summary>
        /// <param name="start">Where the text of the comment, the section or the instruction's value starts.</param>
        /// <param name="marker">The character the closing marker starts with: a hyphen, a bracket or a question mark.</param>
        std::size_t OffsetOfUnclosedEnd(std::string_view text, std::size_t start, char marker, std::size_t leastLeft)
        {
            std::size_t unitsLeft = 0;

            for (std::size_t index = start; index < text.size(); index++)
            {
                unsigned char byte = static_cast<unsigned char>(text[index]);
                unitsLeft += (byte & 0xC0) == 0x80 ? 0 : byte >= 0xF0 ? 2 : 1;
            }

            if (unitsLeft < leastLeft)
            {
                return start;
            }

            std::size_t position = start;

            while (position < text.size())
            {
                char character = text[position];

                if (character == marker)
                {
                    if (marker != '?' && position + 1 < text.size() && text[position + 1] == marker &&
                        position + 2 == text.size())
                    {
                        return position;
                    }

                    if (position + 1 == text.size())
                    {
                        return position;
                    }

                    position++;
                    continue;
                }

                if (character == '\r')
                {
                    if (position + 1 == text.size())
                    {
                        return position;
                    }

                    position += text[position + 1] == '\n' ? 2 : 1;
                    continue;
                }

                std::size_t length = 0;
                DecodeAt(text, position, length);

                if (length == 4 && position + length == text.size())
                {
                    return position;
                }

                position += length;
            }

            return text.size();
        }

        /// <summary>
        ///     Where .NET's parser reports a start tag pugixml refused: at the first character a name, an equals sign, a
        ///     quotation mark or white space cannot stand in, at the first less-than sign in a value the text never closes,
        ///     at the end of the text when it ends in a name or in a value, and at the tag's opening bracket when the text
        ///     ends inside the tag otherwise. Where pugixml stopped when the tag is complete or refused for something else.
        /// </summary>
        std::size_t OffsetOfOpenStartTag(std::string_view text, std::size_t tagStart, std::size_t failure)
        {
            std::size_t position = tagStart + 1;
            auto skipName = [&text, &position]()
            {
                while (position < text.size())
                {
                    std::size_t length = 0;
                    std::uint32_t codePoint = DecodeAt(text, position, length);

                    if (codePoint != ':' &&
                        (codePoint > 0xFFFF || !Porting::IsNCNameChar(static_cast<char16_t>(codePoint))))
                    {
                        return;
                    }

                    position += length;
                }
            };
            auto skipWhiteSpace = [&text, &position]()
            {
                std::size_t start = position;

                while (position < text.size() && IsXmlWhiteSpace(text[position]))
                {
                    position++;
                }

                return position != start;
            };

            skipName();

            while (true)
            {
                bool sawWhiteSpace = skipWhiteSpace();

                if (position >= text.size())
                {
                    return tagStart;
                }

                if (text[position] == '>' || text[position] == '/')
                {
                    return failure;
                }

                // A character that cannot start a name is refused where it stands, and so is a name with no white space
                // before it.
                std::size_t length = 0;
                std::uint32_t codePoint = DecodeAt(text, position, length);

                if (!sawWhiteSpace || codePoint > 0xFFFF || !Porting::IsStartNCNameChar(static_cast<char16_t>(codePoint)))
                {
                    return position;
                }

                skipName();

                if (position >= text.size())
                {
                    return text.size();
                }

                skipWhiteSpace();

                if (position >= text.size())
                {
                    return text.size();
                }

                if (text[position] != '=')
                {
                    return position;
                }

                position++;
                skipWhiteSpace();

                if (position >= text.size())
                {
                    return tagStart;
                }

                if (text[position] != '"' && text[position] != '\'')
                {
                    return position;
                }

                std::size_t close = text.find(text[position], position + 1);

                if (close == std::string_view::npos)
                {
                    std::size_t lessThan = text.find('<', position + 1);
                    return lessThan == std::string_view::npos ? text.size() : lessThan;
                }

                position = close + 1;
            }
        }

        /// <summary>
        ///     Where .NET's parser reports what pugixml refused. A comment, a CDATA section, a processing instruction or a
        ///     document type that the text never closes runs to the end of the text, which is where .NET names it.
        /// </summary>
        std::size_t OffsetOfParseFailure(std::string_view text, const pugi::xml_parse_result& result,
                                         const pugi::xml_document& document)
        {
            std::size_t offset = (std::min)(static_cast<std::size_t>((std::max)(result.offset, std::ptrdiff_t(0))),
                                            text.size());
            bool isAtEnd = text.find_first_not_of(" \t\r\n", offset) == std::string_view::npos;

            switch (result.status)
            {
            case pugi::status_end_element_mismatch:
            {
                // An element the text never closes is refused where the text ends, after any white space, but an end tag
                // the text leaves unfinished is refused where pugixml stopped.
                std::size_t tagStart = text.rfind('<', offset == 0 ? 0 : offset - 1);
                bool isUnfinishedEndTag = tagStart != std::string_view::npos && text.substr(tagStart, 2) == "</" &&
                                          text.find('>', tagStart) == std::string_view::npos;
                return isAtEnd && !isUnfinishedEndTag ? text.size() : offset;
            }
            case pugi::status_bad_start_element:
            case pugi::status_bad_attribute:
            {
                if (result.status == pugi::status_bad_start_element && !isAtEnd)
                {
                    return offset;
                }

                std::size_t tagStart = text.rfind('<', offset);

                // pugixml keeps the element whose attribute it refused as the last one it read, and a less-than sign in
                // the attribute's name is not where the tag starts.
                if (result.status == pugi::status_bad_attribute)
                {
                    for (pugi::xml_node node = document.last_child(); node.type() == pugi::node_element;
                         node = node.last_child())
                    {
                        std::ptrdiff_t nameOffset = node.offset_debug();

                        if (nameOffset > 0 && static_cast<std::size_t>(nameOffset) <= offset &&
                            text[static_cast<std::size_t>(nameOffset) - 1] == '<')
                        {
                            tagStart = static_cast<std::size_t>(nameOffset) - 1;
                        }
                    }
                }

                // An XML declaration's attributes are refused where pugixml stopped.
                bool isDeclaration = tagStart != std::string_view::npos && text.substr(tagStart, 2) == "<?";
                return tagStart == std::string_view::npos || isDeclaration ? offset
                                                                           : OffsetOfOpenStartTag(text, tagStart, offset);
            }
            case pugi::status_bad_comment:
                // pugixml names the start of a comment's text when it finds no end, and the place it stopped otherwise.
                // .NET names the end of the text, before any line breaks that end it.
                if (offset < 4 || text.substr(offset - 4, 4) != "<!--" || text.find("-->", offset) != std::string_view::npos)
                {
                    return offset;
                }

                return OffsetOfUnclosedEnd(text, offset, '-', 3);
            case pugi::status_bad_cdata:
                if (offset < 9 || text.substr(offset - 9, 9) != "<![CDATA[")
                {
                    return offset;
                }

                return text.find("]]>", offset) == std::string_view::npos ? OffsetOfUnclosedEnd(text, offset, ']', 3)
                                                                           : offset;
            case pugi::status_bad_pi:
            {
                // An instruction with a target that the text never closes runs to the end of the text.
                std::size_t start = text.rfind("<?", offset);
                std::size_t targetEnd = start == std::string_view::npos ? offset : start + 2;

                while (targetEnd < text.size() && !IsXmlWhiteSpace(text[targetEnd]) && text[targetEnd] != '?')
                {
                    targetEnd++;
                }

                bool hasTarget = start != std::string_view::npos && targetEnd > start + 2 && offset > targetEnd;
                return hasTarget && text.find("?>", offset) == std::string_view::npos
                           ? OffsetOfUnclosedEnd(text, targetEnd, '?', 0)
                           : offset;
            }
            default:
                return offset;
            }
        }
    }

    struct XmlSpecificationReader::XDocument
    {
        // Port only: from here to the end of the struct, XDocument, the document XDocument.Parse builds, holding pugixml's
        // tree, the text it was parsed from, and where each line of the text starts.

        /// <summary>Parses the text, or fills in the exception XDocument.Parse would throw and returns false.</summary>
        bool Parse(std::string_view text, XmlException& exception);

        XNode GetDocumentType() const;

        XNode GetRoot() const;

        std::vector<XNode> Nodes() const;

        /// <summary>
        ///     The line an offset into the text falls on, counting from 1, where a line feed, a carriage return and the two
        ///     together each end a line, as .NET counts.
        /// </summary>
        int LineAt(std::size_t offset) const;

        std::string_view Text;
        std::vector<std::size_t> LineStarts;
        pugi::xml_document Document;
    };

    struct XmlSpecificationReader::XNode
    {
        // Port only: from here to the end of the struct, XNode, one piece of a parsed document, which System.Xml.Linq hands
        // the C# as an XElement, an XComment, an XText or an XDocumentType, and the C++ as pugixml's node.

        bool IsNull() const
        {
            return !Node;
        }

        bool IsElement() const
        {
            return Node.type() == pugi::node_element;
        }

        bool IsComment() const
        {
            return Node.type() == pugi::node_comment;
        }

        bool IsText() const
        {
            return Node.type() == pugi::node_pcdata || Node.type() == pugi::node_cdata;
        }

        // Port only: AsElement, AsComment and AsText, the type tests "child is XElement childElement" and its kin, which
        // answer this node when it is of the type and null otherwise, as the library's other As members do.
        const XNode* AsElement() const
        {
            return IsElement() ? this : nullptr;
        }

        const XNode* AsComment() const
        {
            return IsComment() ? this : nullptr;
        }

        const XNode* AsText() const
        {
            return IsText() ? this : nullptr;
        }

        XName GetName() const
        {
            std::string_view name = Node.name();
            std::optional<std::string_view> namespaceName = NamespaceOfPrefixInScope(Node, PrefixOf(name));
            return XName{LocalNameOf(name), namespaceName.value_or(std::string_view())};
        }

        std::vector<XAttribute> Attributes() const
        {
            std::vector<XAttribute> attributes;

            for (pugi::xml_attribute attribute : Node.attributes())
            {
                std::string_view name = attribute.name();
                std::string_view prefix = PrefixOf(name);
                std::string_view namespaceName;

                if (name == "xmlns")
                {
                    namespaceName = std::string_view();
                }
                else if (!prefix.empty())
                {
                    namespaceName = NamespaceOfPrefixInScope(Node, prefix).value_or(std::string_view());
                }

                attributes.push_back(XAttribute{XName{LocalNameOf(name), namespaceName}, attribute.value(),
                                                IsNamespaceDeclarationName(name)});
            }

            return attributes;
        }

        std::vector<XNode> Nodes() const
        {
            std::vector<XNode> nodes;

            for (pugi::xml_node child : Node.children())
            {
                nodes.push_back(XNode{child, Document});
            }

            return nodes;
        }

        std::string_view GetDefaultNamespace() const
        {
            return NamespaceOfPrefixInScope(Node, std::string_view()).value_or(std::string_view());
        }

        std::string_view GetValue() const
        {
            return Node.value();
        }

        bool HasLineInfo() const
        {
            return Node.offset_debug() >= 0;
        }

        int GetLineNumber() const
        {
            std::size_t offset = static_cast<std::size_t>(Node.offset_debug());

            // .NET names a document type by its name, as pugixml does, unless its internal subset holds a processing
            // instruction, which moves the line to the last one's.
            if (Node.type() == pugi::node_doctype)
            {
                DocumentTypeChecker checker(Document->Text, DocumentTypeStart(Document->Text, offset));
                checker.Check();

                if (checker.GetLastProcessingInstruction() != NoOffset)
                {
                    offset = checker.GetLastProcessingInstruction();
                }
            }

            return Document->LineAt(offset);
        }

        pugi::xml_node Node;
        const XDocument* Document = nullptr;
    };

    bool XmlSpecificationReader::XDocument::Parse(std::string_view text, XmlException& exception)
    {
        // Port only: from here to the end of the function, the parse XDocument.Parse makes.

        Text = text;
        EarliestError error;
        std::size_t invalidCharacter = FindInvalidCharacter(text);

        if (invalidCharacter < text.size())
        {
            error.Add(invalidCharacter, "Invalid character");
        }

        // The text is already decoded, so a byte order mark is a character, and no document starts with one.
        if (text.substr(0, 3) == "\xEF\xBB\xBF")
        {
            error.Add(0, "Byte order mark at the root level");
        }

        if (text.substr(0, 5) == "<?xml" && text.size() > 5 && (IsXmlWhiteSpace(text[5]) || text[5] == '?'))
        {
            std::size_t declarationError = CheckDeclarationText(text);

            if (declarationError != NoOffset)
            {
                error.Add(declarationError, "Invalid XML declaration");
            }
        }

        pugi::xml_parse_result result = Document.load_buffer(text.data(), text.size(), ParseOptions, pugi::encoding_utf8);

        // The document types .NET's parser reads, whose opening marker is followed by a line break it does not count.
        std::vector<std::size_t> documentTypeStarts;

        for (pugi::xml_node node : Document.children())
        {
            if (node.type() == pugi::node_doctype && node.offset_debug() >= 0)
            {
                documentTypeStarts.push_back(DocumentTypeStart(text, static_cast<std::size_t>(node.offset_debug())));
            }
        }

        if (!result)
        {
            std::size_t failure = OffsetOfParseFailure(text, result, Document);

            // A document type pugixml refused is read from its start, and the first error .NET's parser meets in it is
            // reported in place of where pugixml stopped. One inside an element pugixml refuses at its start, as .NET
            // does.
            // A document type after another, or after the root element, is refused at its start before it is read.
            std::size_t searchFrom = 0;
            bool isMisplaced = false;

            for (pugi::xml_node node : Document.children())
            {
                searchFrom = (std::max)(searchFrom,
                                        static_cast<std::size_t>((std::max)(node.offset_debug(), std::ptrdiff_t(0))));
                isMisplaced = isMisplaced || node.type() == pugi::node_doctype || node.type() == pugi::node_element;
            }

            std::size_t start = text.find("<!DOCTYPE", searchFrom);

            if (result.status == pugi::status_bad_doctype && start < static_cast<std::size_t>(result.offset) &&
                isMisplaced)
            {
                failure = start;
            }
            else if (result.status == pugi::status_bad_doctype && start < static_cast<std::size_t>(result.offset))
            {
                documentTypeStarts.push_back(start);
                std::size_t errorOffset = DocumentTypeChecker(text, start).Check();

                if (errorOffset != NoOffset)
                {
                    failure = errorOffset;
                }
            }

            error.Add(failure, result.description());
        }

        // .NET's parser steps over the character after DOCTYPE without counting it, so a line feed or a lone carriage
        // return there ends no line, and every line after it is numbered one lower.
        LineStarts.assign(1, 0);

        for (std::size_t offset = 0; offset < text.size(); offset++)
        {
            bool isLineBreak = text[offset] == '\n' ||
                               (text[offset] == '\r' && (offset + 1 >= text.size() || text[offset + 1] != '\n'));
            bool isUncounted = std::find(documentTypeStarts.begin(), documentTypeStarts.end(),
                                         offset - std::strlen("<!DOCTYPE")) != documentTypeStarts.end();

            if (isLineBreak && !(isUncounted && offset >= std::strlen("<!DOCTYPE")))
            {
                LineStarts.push_back(offset + 1);
            }
        }

        pugi::xml_node first = Document.first_child();

        while (first && first.offset_debug() < 0)
        {
            first = first.next_sibling();
        }

        if (first)
        {
            const char* pointer = first.type() == pugi::node_element || first.type() == pugi::node_declaration ||
                                          first.type() == pugi::node_pi
                                      ? first.name()
                                      : first.value();
            DocumentChecks checks(text, pointer - first.offset_debug(), error);
            checks.CheckDocument(Document);
        }

        if (error.HasError())
        {
            exception.LineNumber = LineAt(error.GetOffset());
            exception.Message = error.GetDescription();
            return false;
        }

        if (GetRoot().IsNull())
        {
            exception.LineNumber = 0;
            exception.Message = "No document element found";
            return false;
        }

        return true;
    }

    XmlSpecificationReader::XNode XmlSpecificationReader::XDocument::GetDocumentType() const
    {
        for (pugi::xml_node node : Document.children())
        {
            if (node.type() == pugi::node_doctype)
            {
                return XNode{node, this};
            }
        }

        return XNode{pugi::xml_node(), this};
    }

    XmlSpecificationReader::XNode XmlSpecificationReader::XDocument::GetRoot() const
    {
        for (pugi::xml_node node : Document.children())
        {
            if (node.type() == pugi::node_element)
            {
                return XNode{node, this};
            }
        }

        return XNode{pugi::xml_node(), this};
    }

    std::vector<XmlSpecificationReader::XNode> XmlSpecificationReader::XDocument::Nodes() const
    {
        std::vector<XNode> nodes;

        for (pugi::xml_node node : Document.children())
        {
            nodes.push_back(XNode{node, this});
        }

        return nodes;
    }

    int XmlSpecificationReader::XDocument::LineAt(std::size_t offset) const
    {
        return static_cast<int>(std::upper_bound(LineStarts.begin(), LineStarts.end(), offset) - LineStarts.begin());
    }

    Services::Log::TraceLogSink XmlSpecificationReader::DefaultLogSink;

    XmlSpecificationReader::XmlSpecificationReader(ILogSink& logSink)
        : _logSink(&logSink)
    {
    }

    XmlSpecificationReader::XmlSpecificationReader()
        : XmlSpecificationReader(DefaultLogSink)
    {
    }

    ILogSink& XmlSpecificationReader::GetLogSink() const
    {
        return *_logSink;
    }

    bool XmlSpecificationReader::TryRead(std::string_view text, std::string_view sourceDocumentName,
                                         std::shared_ptr<SpecificationNode>& root)
    {
        root = nullptr;

        XDocument document;

        // Port: the parse returns false and fills in the exception where XDocument.Parse throws it into the C#'s catch.
        XmlException exception;

        if (!document.Parse(text, exception))
        {
            // The parser reports text with no root element at line 0, a line no file has, so a report at line 0
            // leaves the line out.
            std::string report = exception.LineNumber > 0
                                     ? "Line " + Porting::FormatInvariant(exception.LineNumber) +
                                           ", the document could not be parsed. " + exception.Message
                                     : "The document could not be parsed. " + exception.Message;
            Services::Log::LogError(*_logSink, sourceDocumentName, report);
            return false;
        }

        // XDocument.Parse reads a document type definition and applies its defaults. An XmlReader set to prohibit
        // one throws with no line number instead, so the parse is allowed to finish and the declaration is refused
        // here, at its own line, before anything it declared is read.
        if (!document.GetDocumentType().IsNull())
        {
            Services::Log::LogError(*_logSink, sourceDocumentName,
                                    "Line " + Porting::FormatInvariant(LineOf(document.GetDocumentType())) +
                                        ", the document declares a document type, and Gaia reads no document type definition");
            return false;
        }

        // Port: the try becomes a test of _buildProblem, which a member refusal sets where the C# throws, once the
        // build has unwound.
        _buildProblem.reset();

        // XDocument.Parse throws for text with no root element, so a document that parsed has one.
        std::shared_ptr<SpecificationNode> builtRoot = BuildNode(document.GetRoot(), sourceDocumentName);

        if (!_buildProblem.has_value())
        {
            if (builtRoot == nullptr)
            {
                return false;
            }

            AttachDocumentComments(document, *builtRoot, sourceDocumentName);
        }

        if (!_buildProblem.has_value())
        {
            root = builtRoot;
            return true;
        }

        // The parser has already refused most of what a node's members refuse, and BuildNode reports an element
        // named xmlns. Anything else a member throws is reported here rather than let out.
        Services::Log::LogError(*_logSink, sourceDocumentName, "The document could not be built. " + *_buildProblem);
        return false;
    }

    std::shared_ptr<SpecificationNode> XmlSpecificationReader::BuildNode(const XNode& element,
                                                                         std::string_view sourceDocumentName)
    {
        int line = LineOf(element);
        std::string elementName(element.GetName().LocalName);
        std::string_view type = "";
        std::optional<std::string_view> typeName = std::nullopt;
        bool isValid = true;

        for (const XAttribute& attribute : element.Attributes())
        {
            if (attribute.IsNamespaceDeclaration)
            {
                isValid = false;
                Services::Log::LogError(*_logSink, sourceDocumentName,
                                        "Line " + Porting::FormatInvariant(line) + ", the " + elementName +
                                            " element declares the XML namespace \"" + std::string(attribute.Value) +
                                            "\", and Gaia reads no XML namespace");
            }
            else if (!attribute.Name.NamespaceName.empty())
            {
                isValid = false;
                Services::Log::LogError(*_logSink, sourceDocumentName,
                                        "Line " + Porting::FormatInvariant(line) + ", the " + elementName +
                                            " element's " + std::string(attribute.Name.LocalName) +
                                            " is in the XML namespace \"" + std::string(attribute.Name.NamespaceName) +
                                            "\", and Gaia reads no XML namespace");
            }
            else if (SpecificationNode::IsTypeName(attribute.Name.LocalName))
            {
                if (typeName.has_value())
                {
                    isValid = false;
                    Services::Log::LogError(*_logSink, sourceDocumentName,
                                            "Line " + Porting::FormatInvariant(line) + ", the " + elementName +
                                                " element carries " + std::string(*typeName) +
                                                " twice, the second time as " + std::string(attribute.Name.LocalName));
                }
                else
                {
                    typeName = attribute.Name.LocalName;
                    type = attribute.Value;
                }
            }
        }

        // An element with no prefix is in the default namespace, so one that is anywhere else was written with a
        // prefix. A default namespace other than none was reported where it was declared.
        if (element.GetName().NamespaceName != element.GetDefaultNamespace())
        {
            isValid = false;
            Services::Log::LogError(*_logSink, sourceDocumentName,
                                    "Line " + Porting::FormatInvariant(line) + ", the " + elementName +
                                        " element is in the XML namespace \"" +
                                        std::string(element.GetName().NamespaceName) +
                                        "\", and Gaia reads no XML namespace");
        }
        else
        {
            // xmlns is a name XML lets an element take and a node refuses, so it is reported here.
            std::optional<std::string> nameProblem = SpecificationNode::NameProblem(elementName);

            if (nameProblem.has_value())
            {
                isValid = false;
                Services::Log::LogError(*_logSink, sourceDocumentName,
                                        "Line " + Porting::FormatInvariant(line) + ", the " + elementName +
                                            " element's name " + *nameProblem);
            }
        }

        std::shared_ptr<SpecificationNode> node = nullptr;

        if (isValid)
        {
            // Port only: the constructor refuses a type TextProblem finds a problem with, by an ArgumentException the C#
            // catches in TryRead. The C++ asks first and unwinds.
            std::optional<std::string> typeProblem = SpecificationNode::TextProblem(type);

            if (typeProblem.has_value())
            {
                _buildProblem = "The type " + *typeProblem + ".";
                return nullptr;
            }

            node = std::make_shared<SpecificationNode>(elementName, type, sourceDocumentName, line, *_logSink);
            isValid = AddAttributes(element, *node);

            // Port only: AddAttributes unwinds the build where SetAttribute would throw.
            if (_buildProblem.has_value())
            {
                return nullptr;
            }
        }

        // Comments gather here until the element they stand above arrives. Whatever is left at the end stood
        // after the last child and belongs to this element.
        std::optional<std::vector<std::string_view>> pendingComments = std::nullopt;

        for (const XNode& child : element.Nodes())
        {
            if (const XNode* childElement = child.AsElement())
            {
                std::shared_ptr<SpecificationNode> childNode = BuildNode(*childElement, sourceDocumentName);

                // Port only: the build of the child unwound where a member would throw.
                if (_buildProblem.has_value())
                {
                    return nullptr;
                }

                if (childNode == nullptr || node == nullptr)
                {
                    isValid = false;

                    if (pendingComments.has_value())
                    {
                        pendingComments->clear();
                    }

                    continue;
                }

                if (pendingComments.has_value())
                {
                    for (std::string_view comment : *pendingComments)
                    {
                        // Port only: AddLeadingComment throws for a comment it refuses.
                        if (RefuseComment(comment))
                        {
                            return nullptr;
                        }

                        childNode->AddLeadingComment(comment);
                    }

                    pendingComments->clear();
                }

                node->AddChild(childNode);
            }
            else if (const XNode* childComment = child.AsComment())
            {
                if (!pendingComments.has_value())
                {
                    pendingComments.emplace();
                }

                pendingComments->push_back(childComment->GetValue());
            }
            else if (const XNode* childText = child.AsText();
                     childText != nullptr && Porting::TrimWhiteSpace(childText->GetValue()).size() > 0)
            {
                Services::Log::LogWarning(*_logSink, sourceDocumentName,
                                          "Line " + Porting::FormatInvariant(LineOf(*childText)) + ", the " + elementName +
                                              " element holds stray text \"" +
                                              std::string(Porting::TrimWhiteSpace(childText->GetValue())) + "\"");
            }
        }

        if (!isValid || node == nullptr)
        {
            return nullptr;
        }

        if (pendingComments.has_value())
        {
            for (std::string_view comment : *pendingComments)
            {
                // Port only: AddTrailingComment throws for a comment it refuses.
                if (RefuseComment(comment))
                {
                    return nullptr;
                }

                node->AddTrailingComment(comment);
            }
        }

        return node;
    }

    bool XmlSpecificationReader::AddAttributes(const XNode& element, SpecificationNode& node)
    {
        bool isValid = true;

        for (const XAttribute& attribute : element.Attributes())
        {
            std::string_view name = attribute.Name.LocalName;

            if (SpecificationNode::IsTypeName(name))
            {
                continue;
            }

            int existingIndex = node.IndexOfAttribute(name);

            if (existingIndex >= 0)
            {
                isValid = false;
                Services::Log::LogError(*_logSink, node.GetSourceDocumentName(),
                                        "Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " +
                                            node.GetNameSpelling() + " element carries " +
                                            node.GetAttributeSpellings()[static_cast<std::size_t>(existingIndex)] +
                                            " twice, the second time as " + std::string(name));
            }
            else
            {
                // Port only: SetAttribute refuses a name NameProblem finds a problem with and a value TextProblem does,
                // by an ArgumentException the C# catches in TryRead. The C++ asks first, keeps the message, and unwinds.
                std::optional<std::string> nameProblem = SpecificationNode::NameProblem(name);

                if (nameProblem.has_value())
                {
                    _buildProblem = "The attribute name \"" + std::string(name) + "\" " + *nameProblem + ".";
                    return false;
                }

                std::optional<std::string> valueProblem = SpecificationNode::TextProblem(attribute.Value);

                if (valueProblem.has_value())
                {
                    _buildProblem = "The value " + *valueProblem + ".";
                    return false;
                }

                node.SetAttribute(name, attribute.Value);
            }
        }

        return isValid;
    }

    void XmlSpecificationReader::AttachDocumentComments(const XDocument& document, SpecificationNode& root,
                                                        std::string_view sourceDocumentName)
    {
        bool rootSeen = false;

        for (const XNode& node : document.Nodes())
        {
            if (node.IsElement())
            {
                rootSeen = true;
            }
            else if (const XNode* comment = node.AsComment())
            {
                if (rootSeen)
                {
                    Services::Log::LogWarning(*_logSink, sourceDocumentName,
                                              "Line " + Porting::FormatInvariant(LineOf(*comment)) +
                                                  ", the comment after the root element is not kept");
                }
                else
                {
                    // Port only: AddLeadingComment throws for a comment it refuses.
                    if (RefuseComment(comment->GetValue()))
                    {
                        return;
                    }

                    root.AddLeadingComment(comment->GetValue());
                }
            }
        }
    }

    int XmlSpecificationReader::LineOf(const XNode& lineInfo)
    {
        return lineInfo.HasLineInfo() ? lineInfo.GetLineNumber() : 0;
    }

    bool XmlSpecificationReader::RefuseComment(std::string_view text)
    {
        std::optional<std::string> problem = SpecificationNode::CommentProblem(text);

        if (problem.has_value())
        {
            _buildProblem = "The comment " + *problem + ".";
            return true;
        }

        return false;
    }
}
