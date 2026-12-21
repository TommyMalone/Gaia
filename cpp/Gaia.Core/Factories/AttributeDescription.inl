#include "Factories/AttributeDescription.h"
#include "Specifications/EnumerationTable.h"

namespace Gaia::Core::Factories
{
    template <typename TEnum>
    inline AttributeDescription AttributeDescription::Enumeration(
        Strings::AiString name,
        std::string_view spelling,
        std::string_view defaultText,
        std::string_view summary)
    {
        const Specifications::EnumerationTable<TEnum>& table = Specifications::EnumerationTable<TEnum>::Readable();
        return AttributeDescription(name, spelling, AttributeKind::Enumeration, false, defaultText, summary,
                                    &table.GetNames());
    }
}
