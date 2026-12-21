#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

namespace Gaia::Core::Strings
{
    /// <summary>A string reduced to a hash, for names that are compared far more often than they are read.</summary>
    /// <remarks>
    ///     <para>
    ///         The text is hashed once in the constructor, so a comparison is a single integer test and a lookup never walks
    ///         the characters. The text is lower cased before hashing, which makes every comparison case insensitive.
    ///     </para>
    ///     <para>A default AiString, which a field or an out parameter holds before anything assigns it, is Empty.</para>
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.4.1</seealso>
    // Port: IEquatable<AiString>, which C++ has no interface for. Equals(AiString) and the operators are ported.
    class AiString
    {
    private:
        /// <summary>The hash XOR the hash of empty text, so the empty string is stored as zero and a default AiString is Empty.</summary>
        std::uint64_t _hashXorEmpty = 0;

    public:
        // Port only: AiString(), the default every C# struct has without declaring one.
        AiString();

        /// <summary>The hash this string was reduced to.</summary>
        std::uint64_t GetHash() const;

        /// <summary>Creates a string from its text, registering the text with <see cref="AiStringTable" />.</summary>
        AiString(std::string_view text);

        // Port only: AiString(const char*), so a literal converts in one step as the implicit operator lets it in C#.
        AiString(const char* text);

        // Port only: AiString(const std::string&), so a std::string converts in one step as the implicit operator lets
        // it in C#.
        AiString(const std::string& text);

        /// <summary>The string made from empty text, which a default AiString also is.</summary>
        static const AiString Empty;

        /// <summary>The text this string was made from, for debug output.</summary>
        const std::string& GetText() const;

        /// <summary>True if this string is Empty, made from empty text or never assigned.</summary>
        bool IsEmpty() const;

        bool Equals(AiString other) const;

        // Not in C++: Equals(object), C++ has no common object type to compare against, so only Equals(AiString) is
        // ported.

        int GetHashCode() const;

        friend bool operator==(AiString left, AiString right);

        friend bool operator!=(AiString left, AiString right);

        // Port: the implicit operator from string, which the constructors taking text give in C++ by not being explicit.

        const std::string& ToString() const;
    };
}

// Port only: std::hash<AiString>, so an AiString keys a std::unordered_map as it keys a Dictionary through GetHashCode.
template <>
struct std::hash<Gaia::Core::Strings::AiString>
{
    std::size_t operator()(Gaia::Core::Strings::AiString value) const noexcept;
};
