#include "Helpers/TraceComparison.h"

namespace Gaia::Core::Tests::Helpers
{
    template <typename TNumber>
    inline bool Parse(const std::string& field, TNumber& value)
    {
        const char* last = field.data() + field.size();
        std::from_chars_result result = std::from_chars(field.data(), last, value);

        return result.ec == std::errc() && result.ptr == last;
    }

    template <typename TNumber, typename TBits>
    inline bool SameNumber(const std::string& expected, const std::string& actual)
    {
        TNumber expectedValue{};
        TNumber actualValue{};

        return Parse(expected, expectedValue) && Parse(actual, actualValue) && std::isfinite(expectedValue) &&
               std::bit_cast<TBits>(expectedValue) == std::bit_cast<TBits>(actualValue);
    }
}
