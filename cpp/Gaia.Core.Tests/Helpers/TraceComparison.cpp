// Port only: this file has no C# twin. See TraceComparison.h.

#include "Helpers/TraceComparison.h"

namespace Gaia::Core::Tests::Helpers
{
    std::vector<std::string> Split(std::string_view text, char separator)
    {
        std::vector<std::string> pieces;
        std::size_t start = 0;

        while (true)
        {
            std::size_t end = text.find(separator, start);
            pieces.emplace_back(text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start));

            if (end == std::string_view::npos)
            {
                return pieces;
            }

            start = end + 1;
        }
    }

    std::vector<std::string> SplitOption(const std::string& field)
    {
        std::size_t weightMark = field.rfind(':');

        if (weightMark == std::string::npos || weightMark == 0)
        {
            return {field};
        }

        std::size_t rankMark = field.rfind(':', weightMark - 1);

        if (rankMark == std::string::npos)
        {
            return {field};
        }

        return {field.substr(0, rankMark), field.substr(rankMark + 1, weightMark - rankMark - 1),
                field.substr(weightMark + 1)};
    }

    bool SameFloat(const std::string& expected, const std::string& actual)
    {
        return SameNumber<float, std::uint32_t>(expected, actual);
    }

    bool SameDouble(const std::string& expected, const std::string& actual)
    {
        return SameNumber<double, std::uint64_t>(expected, actual);
    }

    bool SameInteger(const std::string& expected, const std::string& actual)
    {
        long long expectedValue = 0;
        long long actualValue = 0;

        return Parse(expected, expectedValue) && Parse(actual, actualValue) && expectedValue == actualValue;
    }

    bool SameLine(const std::string& expected, const std::string& actual, std::size_t firstOptionField)
    {
        std::vector<std::string> expectedFields = Split(expected, '\t');
        std::vector<std::string> actualFields = Split(actual, '\t');

        if (expectedFields.size() != actualFields.size() || expectedFields.size() < firstOptionField + 1)
        {
            return false;
        }

        int expectedCycle = 0;
        int actualCycle = 0;

        if (!Parse(expectedFields[0], expectedCycle) || !Parse(actualFields[0], actualCycle) ||
            expectedCycle != actualCycle)
        {
            return false;
        }

        if (!SameDouble(expectedFields[1], actualFields[1]))
        {
            return false;
        }

        for (std::size_t index = 2; index < firstOptionField; index++)
        {
            if (expectedFields[index] != actualFields[index])
            {
                return false;
            }
        }

        // Each option is name:rank:weight, so its last two colons mark off its numbers.
        for (std::size_t index = firstOptionField; index < expectedFields.size(); index++)
        {
            std::vector<std::string> expectedParts = SplitOption(expectedFields[index]);
            std::vector<std::string> actualParts = SplitOption(actualFields[index]);

            if (expectedParts.size() != 3 || actualParts.size() != 3 || expectedParts[0] != actualParts[0] ||
                !SameFloat(expectedParts[1], actualParts[1]) || !SameFloat(expectedParts[2], actualParts[2]))
            {
                return false;
            }
        }

        return true;
    }

    bool SameHistoryLine(const std::string& expected, const std::string& actual)
    {
        std::vector<std::string> expectedFields = Split(expected, '\t');

        if (expectedFields[0] == "brain")
        {
            return SameFields(expected, actual, {FieldKind::Text, FieldKind::Text, FieldKind::Integer});
        }

        if (expectedFields[0] == "reasoner")
        {
            return SameFields(expected, actual,
                              {FieldKind::Text, FieldKind::Text, FieldKind::Integer, FieldKind::Integer,
                               FieldKind::Integer});
        }

        if (expectedFields[0] == "cycle")
        {
            return SameFields(expected, actual,
                              {FieldKind::Text, FieldKind::Integer, FieldKind::Float, FieldKind::Text,
                               FieldKind::Integer});
        }

        if (expectedFields[0] == "record")
        {
            // A rank of WeightValues.NoRank is written none, which is text.
            FieldKind rankKind = expectedFields.size() > 2 && expectedFields[2] == "none" ? FieldKind::Text
                                                                                          : FieldKind::Float;

            return SameFields(expected, actual,
                              {FieldKind::Text, FieldKind::Text, rankKind, FieldKind::Float, FieldKind::Text});
        }

        // Any other line, a legend line among them, holds no number.
        return expected == actual;
    }

    bool SameFields(const std::string& expected, const std::string& actual, const std::vector<FieldKind>& kinds)
    {
        std::vector<std::string> expectedFields = Split(expected, '\t');
        std::vector<std::string> actualFields = Split(actual, '\t');

        if (expectedFields.size() != kinds.size() || actualFields.size() != kinds.size())
        {
            return false;
        }

        for (std::size_t index = 0; index < kinds.size(); index++)
        {
            bool isSame = false;

            switch (kinds[index])
            {
            case FieldKind::Text:
                isSame = expectedFields[index] == actualFields[index];
                break;
            case FieldKind::Integer:
                isSame = SameInteger(expectedFields[index], actualFields[index]);
                break;
            case FieldKind::Float:
                isSame = SameFloat(expectedFields[index], actualFields[index]);
                break;
            }

            if (!isSame)
            {
                return false;
            }
        }

        return true;
    }
}
