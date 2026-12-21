#include "Strings/AiString.h"

#include "Strings/AiStringTable.h"

namespace Gaia::Core::Strings
{
    AiString::AiString() = default;

    std::uint64_t AiString::GetHash() const
    {
        return _hashXorEmpty ^ AiStringTable::EmptyTextHash;
    }

    AiString::AiString(std::string_view text)
    {
        _hashXorEmpty = AiStringTable::Register(text) ^ AiStringTable::EmptyTextHash;
    }

    AiString::AiString(const char* text) : AiString(std::string_view(text))
    {
    }

    AiString::AiString(const std::string& text) : AiString(std::string_view(text))
    {
    }

    const AiString AiString::Empty = AiString(std::string_view());

    const std::string& AiString::GetText() const
    {
        return AiStringTable::GetText(GetHash());
    }

    bool AiString::IsEmpty() const
    {
        return GetHash() == Empty.GetHash();
    }

    bool AiString::Equals(AiString other) const
    {
        return _hashXorEmpty == other._hashXorEmpty;
    }

    int AiString::GetHashCode() const
    {
        // Port only: ulong.GetHashCode, the low word XOR the high word, written out.
        std::uint64_t hash = GetHash();

        return static_cast<int>(static_cast<std::uint32_t>(hash) ^ static_cast<std::uint32_t>(hash >> 32));
    }

    bool operator==(AiString left, AiString right)
    {
        return left.Equals(right);
    }

    bool operator!=(AiString left, AiString right)
    {
        return !left.Equals(right);
    }

    std::string AiString::ToString() const
    {
        return GetText();
    }
}

std::size_t std::hash<Gaia::Core::Strings::AiString>::operator()(Gaia::Core::Strings::AiString value) const noexcept
{
    return static_cast<std::size_t>(static_cast<std::uint32_t>(value.GetHashCode()));
}
