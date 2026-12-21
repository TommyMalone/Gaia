#include "Specifications/ValueParsing.h"

#include "Porting/NumberParsing.h"
#include "Porting/Utf16.h"

namespace Gaia::Core::Specifications
{
    namespace
    {
        // Port only: string.Split(','), every piece between the separators in order, an empty piece included, as views
        // into the text. The separator is ASCII, so no byte of a longer UTF-8 sequence can be taken for it, and the pieces
        // are the ones .NET cuts from the same text.
        std::vector<std::string_view> Split(std::string_view text, char separator)
        {
            std::vector<std::string_view> pieces;
            std::size_t start = 0;

            for (std::size_t index = 0; index < text.size(); index++)
            {
                if (text[index] == separator)
                {
                    pieces.push_back(text.substr(start, index - start));
                    start = index + 1;
                }
            }

            pieces.push_back(text.substr(start));
            return pieces;
        }
    }

    bool ValueParsing::TryParseBool(std::string_view text, bool& value)
    {
        // An attribute's name matches in any casing, so its value is taken in any casing as well, and the chapter's
        // Veto="True" reads as true.
        if (Porting::EqualsOrdinalIgnoreCase(text, "true"))
        {
            value = true;
            return true;
        }

        if (Porting::EqualsOrdinalIgnoreCase(text, "false"))
        {
            value = false;
            return true;
        }

        value = false;
        return false;
    }

    bool ValueParsing::TryParseInt(std::string_view text, int& value)
    {
        return Porting::TryParseInvariantInt(text, value);
    }

    bool ValueParsing::TryParseFloat(std::string_view text, float& value)
    {
        return Porting::TryParseInvariantFloat(text, value);
    }

    bool ValueParsing::TryParseVector2(std::string_view text, Spatial::Vector2& value)
    {
        float parts[2] = {};

        if (TryParseTuple(text, parts))
        {
            value = Spatial::Vector2(parts[0], parts[1]);
            return true;
        }

        value = Spatial::Vector2();
        return false;
    }

    bool ValueParsing::TryParseVector3(std::string_view text, Spatial::Vector3& value)
    {
        float parts[3] = {};

        if (TryParseTuple(text, parts))
        {
            value = Spatial::Vector3(parts[0], parts[1], parts[2]);
            return true;
        }

        value = Spatial::Vector3();
        return false;
    }

    bool ValueParsing::TryParseRotation(std::string_view text, float& pitch, float& yaw, float& roll)
    {
        float parts[3] = {};

        if (TryParseTuple(text, parts))
        {
            pitch = parts[0];
            yaw = parts[1];
            roll = parts[2];
            return true;
        }

        pitch = 0.0f;
        yaw = 0.0f;
        roll = 0.0f;
        return false;
    }

    bool ValueParsing::TryMatchChoice(std::string_view text, const std::vector<std::string>& choices,
                                      std::string_view& choice)
    {
        for (std::size_t index = 0; index < choices.size(); index++)
        {
            if (Porting::EqualsOrdinalIgnoreCase(text, choices[index]))
            {
                choice = choices[index];
                return true;
            }
        }

        choice = std::string_view();
        return false;
    }

    bool ValueParsing::TryParseTuple(std::string_view text, std::span<float> parts)
    {
        std::string_view trimmed = Porting::TrimWhiteSpace(text);

        if (trimmed.size() >= 2 && trimmed[0] == '(' && trimmed[trimmed.size() - 1] == ')')
        {
            std::vector<std::string_view> texts = Split(trimmed.substr(1, trimmed.size() - 2), ',');

            if (texts.size() == parts.size())
            {
                std::size_t parsed = 0;

                while (parsed < parts.size() && TryParseFloat(texts[parsed], parts[parsed]))
                {
                    parsed++;
                }

                if (parsed == parts.size())
                {
                    return true;
                }
            }
        }

        return false;
    }
}
