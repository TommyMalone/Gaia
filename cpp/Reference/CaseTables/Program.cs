using System.Globalization;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;

namespace Gaia.Core.Reference.CaseTables;

/// <summary>
///     Writes the C++ port's case tables, cpp/Gaia.Core/Porting/CaseTables.h, from what .NET 10 itself gives for every
///     UTF-16 code unit and every supplementary code point.
/// </summary>
/// <remarks>
///     <para>
///         Run from the repository root as dotnet run --project cpp/Reference/CaseTables -- cpp/Gaia.Core/Porting/CaseTables.h.
///         The values check (ValuesSpec in the C++ specs, with the golden files cpp/Reference/DotNetValues writes) then
///         compares the port's lowering and case-blind comparison with .NET's over the whole Unicode range.
///     </para>
///     <para>
///         char.ToLowerInvariant is public, and is read for every code unit. StringComparison.OrdinalIgnoreCase compares
///         the upper case of each code unit by System.Globalization.OrdinalCasing.ToUpper, a table frozen at an older
///         Unicode version that maps U+0131 and U+017F to themselves, and the upper case of each surrogate pair by
///         CharUnicodeInfo.ToUpper of its code point. Neither is public, so they are read by reflection, and every mapping
///         read is then checked against string.Equals with StringComparison.OrdinalIgnoreCase before anything is written.
///     </para>
/// </remarks>
internal static class Program
{
    private const BindingFlags AnyStatic = BindingFlags.Static | BindingFlags.Public | BindingFlags.NonPublic;

    /// <summary>The upper case OrdinalIgnoreCase compares a code unit by.</summary>
    private static readonly Func<char, char> OrdinalUpper =
        Internal<Func<char, char>>("System.Globalization.OrdinalCasing", "ToUpper", typeof(char));

    /// <summary>The upper case OrdinalIgnoreCase compares a surrogate pair by, from its code point.</summary>
    private static readonly Func<uint, uint> ScalarUpper =
        Internal<Func<uint, uint>>("System.Globalization.CharUnicodeInfo", "ToUpper", typeof(uint));

    /// <summary>The lower case of a code point by .NET's own Unicode data, used only as a candidate to check against.</summary>
    private static readonly Func<uint, uint> ScalarLower =
        Internal<Func<uint, uint>>("System.Globalization.CharUnicodeInfo", "ToLower", typeof(uint));

    private static int Main(string[] args)
    {
        if (args.Length != 1)
        {
            Console.Error.WriteLine("Usage: CaseTables <path of the C++ header to write>");
            return 1;
        }

        List<(int From, int To)> lowerInvariant = new();
        List<(int From, int To)> ordinalUpper = new();
        List<(int From, int To)> ordinalUpperSupplementary = new();

        for (int unit = 0; unit <= 0xFFFF; unit++)
        {
            char lower = char.ToLowerInvariant((char)unit);
            char upper = OrdinalUpper((char)unit);

            if (lower != unit)
            {
                lowerInvariant.Add((unit, lower));
            }

            if (upper != unit)
            {
                ordinalUpper.Add((unit, upper));
            }
        }

        for (int scalar = 0x10000; scalar <= 0x10FFFF; scalar++)
        {
            uint upper = ScalarUpper((uint)scalar);

            if (upper != scalar)
            {
                Require(upper >= 0x10000 && upper <= 0x10FFFF, $"U+{scalar:X} upper cases out of its plane, to U+{upper:X}");
                ordinalUpperSupplementary.Add((scalar, (int)upper));
            }
        }

        CheckCodeUnits();
        CheckSupplementary();

        File.WriteAllText(args[0], Header(lowerInvariant, ordinalUpper, ordinalUpperSupplementary), new UTF8Encoding(false));
        Console.WriteLine($"LowerInvariant: {lowerInvariant.Count} pairs, OrdinalUpper: {ordinalUpper.Count} pairs, " +
                          $"OrdinalUpperSupplementary: {ordinalUpperSupplementary.Count} pairs");
        return 0;
    }

    /// <summary>
    ///     Checks OrdinalUpper against string.Equals: every code unit against each case partner .NET or ICU gives it, and
    ///     every code unit against the first of those that share its upper case.
    /// </summary>
    private static void CheckCodeUnits()
    {
        Dictionary<char, char> firstOfUpper = new();

        for (int value = 0; value <= 0xFFFF; value++)
        {
            char unit = (char)value;
            char upper = OrdinalUpper(unit);
            char[] candidates =
            {
                upper, char.ToUpperInvariant(unit), char.ToLowerInvariant(unit), (char)ScalarUpper(unit), (char)ScalarLower(unit),
                firstOfUpper.TryGetValue(upper, out char first) ? first : unit,
            };

            firstOfUpper.TryAdd(upper, unit);

            foreach (char candidate in candidates)
            {
                bool isEqual = string.Equals(unit.ToString(), candidate.ToString(), StringComparison.OrdinalIgnoreCase);
                Require(isEqual == (upper == OrdinalUpper(candidate)),
                    $"string.Equals of U+{value:X4} and U+{(int)candidate:X4} is {isEqual}, which the upper cases read do not give");
            }
        }
    }

    /// <summary>Checks ScalarUpper against string.Equals of surrogate pairs, as CheckCodeUnits checks OrdinalUpper.</summary>
    private static void CheckSupplementary()
    {
        Dictionary<uint, int> firstOfUpper = new();

        for (int scalar = 0x10000; scalar <= 0x10FFFF; scalar++)
        {
            uint upper = ScalarUpper((uint)scalar);
            Rune rune = new(scalar);
            int[] candidates =
            {
                (int)upper, Rune.ToUpperInvariant(rune).Value, Rune.ToLowerInvariant(rune).Value, (int)ScalarLower((uint)scalar),
                firstOfUpper.TryGetValue(upper, out int first) ? first : scalar,
            };

            firstOfUpper.TryAdd(upper, scalar);

            foreach (int candidate in candidates)
            {
                bool isEqual = string.Equals(char.ConvertFromUtf32(scalar), char.ConvertFromUtf32(candidate),
                    StringComparison.OrdinalIgnoreCase);
                bool isExpected = candidate >= 0x10000 && upper == ScalarUpper((uint)candidate);
                Require(isEqual == isExpected,
                    $"string.Equals of U+{scalar:X} and U+{candidate:X} is {isEqual}, which the upper cases read do not give");
            }
        }
    }

    private static string Header(List<(int From, int To)> lowerInvariant, List<(int From, int To)> ordinalUpper,
        List<(int From, int To)> ordinalUpperSupplementary)
    {
        StringBuilder text = new();
        text.Append(
            $$"""
            #pragma once

            // Port only: this file has no C# twin, and is generated: do not edit it. cpp/Reference/CaseTables wrote it from
            // {{RuntimeDescription()}}, by running, from the repository root,
            // dotnet run --project cpp/Reference/CaseTables -- cpp/Gaia.Core/Porting/CaseTables.h
            //
            // Each table lists, sorted by the code it maps from, only the codes a mapping changes, so a code not found maps
            // to itself. Porting/Utf16.cpp looks them up by binary search, which allocates nothing.
            // - LowerInvariant: char.ToLowerInvariant of every UTF-16 code unit, the simple lower case mapping as the
            //   runtime's ICU has it, with U+0130 kept as it is. A surrogate is left alone, so the hash, which lowers code
            //   unit by code unit as the C# does, leaves a character beyond U+FFFF as it is.
            // - OrdinalUpper: the upper case StringComparison.OrdinalIgnoreCase compares a code unit by,
            //   System.Globalization.OrdinalCasing.ToUpper, the simple upper case mapping of a Unicode version older than the
            //   runtime's own, which keeps U+0131 and U+017F as they are.
            // - OrdinalUpperSupplementary: the upper case StringComparison.OrdinalIgnoreCase compares a surrogate pair by when
            //   both texts hold one at the same place, CharUnicodeInfo.ToUpper of the pair's code point.
            // The generator read the last two by reflection, since .NET does not make them public, and checked every
            // mapping it read against string.Equals with StringComparison.OrdinalIgnoreCase before writing this file.

            namespace Gaia::Core::Porting::CaseTables
            {
                /// <summary>One UTF-16 code unit and what a mapping makes of it.</summary>
                struct UnitPair
                {
                    char16_t From;
                    char16_t To;
                };

                /// <summary>One code point beyond U+FFFF and what a mapping makes of it.</summary>
                struct ScalarPair
                {
                    char32_t From;
                    char32_t To;
                };


            """);
        AppendTable(text, "LowerInvariant", "UnitPair", 4, lowerInvariant,
            "char.ToLowerInvariant, for every code unit it changes.");
        text.Append('\n');
        AppendTable(text, "OrdinalUpper", "UnitPair", 4, ordinalUpper,
            "The upper case OrdinalIgnoreCase compares a code unit by, for every code unit it changes.");
        text.Append('\n');
        AppendTable(text, "OrdinalUpperSupplementary", "ScalarPair", 5, ordinalUpperSupplementary,
            "The upper case OrdinalIgnoreCase compares a surrogate pair by, for each pair it changes.");
        text.Append("}\n");
        return text.ToString();
    }

    private static void AppendTable(StringBuilder text, string name, string type, int digits, List<(int From, int To)> pairs,
        string summary)
    {
        // As many pairs as fit in a line of 120 characters.
        int pairsPerLine = digits == 4 ? 6 : 5;

        text.Append($"    /// <summary>{summary}</summary>\n");
        text.Append($"    inline constexpr {type} {name}[] = {{\n");

        for (int index = 0; index < pairs.Count; index += pairsPerLine)
        {
            IEnumerable<string> line = pairs.Skip(index).Take(pairsPerLine).Select(pair =>
                "{0x" + pair.From.ToString("X" + digits, CultureInfo.InvariantCulture) + ", 0x" +
                pair.To.ToString("X" + digits, CultureInfo.InvariantCulture) + "},");
            text.Append("        ").Append(string.Join(' ', line)).Append('\n');
        }

        text.Append("    };\n");
    }

    /// <summary>The runtime's version, the ICU it loaded, and the platform, as the header records them.</summary>
    private static string RuntimeDescription()
    {
        MethodInfo? icuVersion = typeof(object).Assembly.GetType("Interop+Globalization")?.GetMethod("GetICUVersion", AnyStatic);
        string icu = "no ICU";

        if (icuVersion != null)
        {
            int version = (int)icuVersion.Invoke(null, null)!;
            icu = $"ICU {version >> 24}.{(version >> 16) & 0xFF}";
        }

        return $".NET {Environment.Version} ({icu}, {RuntimeInformation.RuntimeIdentifier})";
    }

    private static TDelegate Internal<TDelegate>(string typeName, string methodName, Type parameter) where TDelegate : Delegate
    {
        Type type = typeof(object).Assembly.GetType(typeName, true)!;
        MethodInfo method = type.GetMethod(methodName, AnyStatic, new[] { parameter }) ??
                            throw new InvalidOperationException($"{typeName}.{methodName}({parameter.Name}) is not in this runtime.");
        return method.CreateDelegate<TDelegate>();
    }

    private static void Require(bool condition, string message)
    {
        if (!condition)
        {
            throw new InvalidOperationException(message);
        }
    }
}
