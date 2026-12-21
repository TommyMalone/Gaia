#include "Factories/DescriptionBuilder.h"

namespace Gaia::Core::Factories
{
    template <typename TEnum>
    inline AttributeDescription DescriptionBuilder::Enumeration(std::string_view spelling, std::string_view defaultText,
                                                               std::string_view summary)
    {
        return Record(AttributeDescription::Enumeration<TEnum>(spelling, spelling, defaultText, summary));
    }
}
