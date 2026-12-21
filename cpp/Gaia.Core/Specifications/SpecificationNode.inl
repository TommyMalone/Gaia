#include "Specifications/SpecificationNode.h"

#include <algorithm>
#include <cstddef>
#include <iterator>

#include "Specifications/ValueParsing.h"

namespace Gaia::Core::Specifications
{
    template <typename TEnum>
    inline bool SpecificationNode::TryGetEnumeration(Strings::AiString name, TEnum& value) const
    {
        const EnumerationTable<TEnum>& table = EnumerationTable<TEnum>::Readable();
        value = TEnum{};
        // Port only: the local the C# declares inside the call as out string? text.
        std::string_view text;
        return TryGetText(name, text) && TryParseEnumeration(table, name, text, value);
    }

    template <typename TEnum>
    inline bool SpecificationNode::ReadEnumeration(Strings::AiString name, TEnum& value) const
    {
        const EnumerationTable<TEnum>& table = EnumerationTable<TEnum>::Readable();
        value = TEnum{};
        // Port only: the local the C# declares inside the call as out string? text.
        std::string_view text;

        if (!TryGetText(name, text))
        {
            ReportMissing(name);
            return false;
        }

        return TryParseEnumeration(table, name, text, value);
    }

    template <typename TEnum>
    inline bool SpecificationNode::TryParseEnumeration(const EnumerationTable<TEnum>& table, Strings::AiString name,
                                                       std::string_view text, TEnum& value) const
    {
        // Port only: the local the C# declares inside the call as out string choice.
        std::string_view choice;

        if (ValueParsing::TryMatchChoice(text, table.GetNames(), choice))
        {
            auto found = std::find(table.GetNames().begin(), table.GetNames().end(), choice);
            value = table.GetValues()[static_cast<std::size_t>(std::distance(table.GetNames().begin(), found))];
            return true;
        }

        ReportMalformed(name, text, table.GetExpected());
        value = TEnum{};
        return false;
    }
}
