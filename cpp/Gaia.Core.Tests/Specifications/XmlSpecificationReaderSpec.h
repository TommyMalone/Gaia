#pragma once

// Port only: the fixture of XmlSpecificationReaderSpec.cpp, declared in a header because XmlSpecificationWriterSpec.cpp
// reads its SweepCategory and SweepShapes as the C# reads the fixture's internal members.

#include <array>
#include <memory>
#include <string>
#include <string_view>

#include <Helpers/RecordingLogSink.h>
#include <Specifications/XmlSpecificationReader.h>

namespace Gaia::Core::Tests::Specifications
{
    /// <summary>Covers <see cref="XmlSpecificationReader" />, the trees it builds and the documents it refuses.</summary>
    /// <remarks>
    ///     Reports are observed through a <see cref="RecordingLogSink" /> and are filed under the source name the reader
    ///     was handed, which is what the expected entries' channel shows.
    /// </remarks>
    class XmlSpecificationReaderSpec
    {
    public:
        XmlSpecificationReaderSpec()
        {
            BuildReader();
        }

        void BuildReader()
        {
            _logSink = std::make_unique<Helpers::RecordingLogSink>();
            _reader = std::make_unique<Core::Specifications::XmlSpecificationReader>(*_logSink);
        }

    protected:
        static constexpr std::string_view SourceName = "test.xml";

        static constexpr std::string_view Snippet = "<Option Type=\"ConsiderationAndAction\" Name=\"Snipe\">\n"
                                                    "    <!-- The marketplace kill zone. -->\n"
                                                    "    <Region Type=\"Circle\" Origin=\"(0, 0, 150)\" Radius=\"40\"/>\n"
                                                    "    <Action Type=\"Pause\" Duration=\"2\"/>\n"
                                                    "</Option>";

    public:
        /// <summary>The category of a test that tries every character, which takes seconds where the others take milliseconds.</summary>
        /// <remarks>
        ///     A run that leaves the category out, with the filter TestCategory!=Sweep, skips them, and a run before landing
        ///     keeps them.
        /// </remarks>
        // Port: doctest has no categories, so the name marks the sweeps for a reader. A run leaves them out with
        // --test-case-exclude=*WhateverCharacter*,*EveryDocument*,*EveryTree*.
        // Internal to the library.
        static constexpr std::string_view SweepCategory = "Sweep";

        /// <summary>The documents the sweeps of this spec and of <see cref="XmlSpecificationWriterSpec" /> fill in.</summary>
        /// <remarks>Each sweep replaces {c} with a character as itself and {x} with the same character's number in hexadecimal.</remarks>
        // Internal to the library.
        static constexpr std::array<std::string_view, 18> SweepShapes{
            "<{c}/>",
            "<a{c}/>",
            "<a {c}=\"v\"/>",
            "<a b{c}=\"v\"/>",
            "<a v=\"{c}\"/>",
            "<a v=\"&#x{x};\"/>",
            "<a Type=\"{c}\"/>",
            "<a Type=\"&#x{x};\"/>",
            "<!--{c}--><a/>",
            "<a><!--{c}--><b/></a>",
            "<a><!--x{c}--></a>",
            "<a>{c}</a>",
            "<a {c}=\"1\" k=\"2\"/>",
            "<a t{c}pe=\"1\" Type=\"2\"/>",
            "<{c}:a xmlns:{c}=\"urn:p\"/>",
            "<a xmlns:p=\"urn:p\" p:{c}=\"1\"/>",
            "<!DOCTYPE a [<!ATTLIST a {c} CDATA \"1\">]><a k=\"2\"/>",
            "<!DOCTYPE a [<!ENTITY e \"{c}\">]><a v=\"&e;\"/>",
        };

        // Port only: Replace, string.Replace with an ordinal search, which the two sweeps call to fill in a shape.
        static std::string Replace(std::string_view text, std::string_view oldValue, std::string_view newValue)
        {
            std::string replaced;
            std::size_t start = 0;

            for (std::size_t found = text.find(oldValue); found != std::string_view::npos;
                 found = text.find(oldValue, start))
            {
                replaced.append(text.substr(start, found - start)).append(newValue);
                start = found + oldValue.size();
            }

            replaced.append(text.substr(start));
            return replaced;
        }

        // Port only: CharacterToString, char.ToString() for a C# char, the UTF-8 of one UTF-16 code unit, with a lone
        // surrogate written in its own three-byte form, which is how the port spells a C# string holding that unit (see
        // "Text that is not well-formed UTF-8" under "Calls made").
        static std::string CharacterToString(int character)
        {
            std::string bytes;

            if (character < 0x80)
            {
                bytes += static_cast<char>(character);
            }
            else if (character < 0x800)
            {
                bytes += static_cast<char>(0xC0 | (character >> 6));
                bytes += static_cast<char>(0x80 | (character & 0x3F));
            }
            else
            {
                bytes += static_cast<char>(0xE0 | (character >> 12));
                bytes += static_cast<char>(0x80 | ((character >> 6) & 0x3F));
                bytes += static_cast<char>(0x80 | (character & 0x3F));
            }

            return bytes;
        }

    protected:
        std::unique_ptr<Helpers::RecordingLogSink> _logSink;
        std::unique_ptr<Core::Specifications::XmlSpecificationReader> _reader;
    };
}
