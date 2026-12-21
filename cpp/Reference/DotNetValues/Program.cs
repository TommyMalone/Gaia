using System.Text;

namespace Gaia.Core.Reference.DotNetValues;

/// <summary>
///     Writes one golden file per item of the values check: inputs, and what .NET 10 gives for them, for every place the
///     C++ port stands in for a .NET library call.
/// </summary>
/// <remarks>
///     <para>
///         Run from the repository root as dotnet run --project cpp/Reference/DotNetValues -- cpp/Gaia.Core.Tests/Golden/values.
///         ValuesSpec in the C++ specs reads each file, computes the same values with the port's own code, and compares
///         every line.
///     </para>
///     <para>
///         An item is one function here that fills a <see cref="GoldenFile" />, one entry in <see cref="Items" />, and one
///         test in ValuesSpec that reads the file. Each item's random lines come from its own SplitMix64 seed, so adding an
///         item changes no other file.
///     </para>
/// </remarks>
internal static class Program
{
    /// <summary>Every item: its file name, what it holds, and the function that writes it.</summary>
    private static readonly (string Name, string Description, Action<GoldenFile> Write)[] Items =
    {
        ("parse_float", "ValueParsing.TryParseFloat, float.TryParse with NumberStyles.Float and the invariant culture", NumberReading.ParseFloat),
        ("parse_int", "ValueParsing.TryParseInt, int.TryParse with NumberStyles.Integer and the invariant culture", NumberReading.ParseInt),
        ("parse_bool", "ValueParsing.TryParseBool, true or false compared with StringComparison.OrdinalIgnoreCase", NumberReading.ParseBool),
        ("utf8_decode", "Encoding.UTF8.GetString, as UTF-16 code units", TextValues.Utf8Decode),
        ("trim", "string.Trim over text decoded from UTF-8, written back as UTF-8", TextValues.Trim),
        ("lower_invariant", "char.ToLowerInvariant of every UTF-16 code unit", TextValues.LowerInvariant),
        ("equals_ignore_case", "string.Equals with StringComparison.OrdinalIgnoreCase", TextValues.EqualsIgnoreCase),
        ("hash", "AiStringTable.Register of text decoded from UTF-8, and AiString.GetHashCode, which is ulong.GetHashCode of that hash", TextValues.Hash),
        ("math_max", "MathF.Max", MathValues.Max),
        ("math_min", "MathF.Min", MathValues.Min),
        ("math_abs", "MathF.Abs", MathValues.Abs),
        ("math_sqrt", "MathF.Sqrt", MathValues.Sqrt),
        ("math_clamp_float", "Math.Clamp of floats", MathValues.ClampFloat),
        ("math_clamp_int", "Math.Clamp of ints", MathValues.ClampInt),
        ("math_sin", "MathF.Sin", MathValues.Sin),
        ("math_cos", "MathF.Cos", MathValues.Cos),
        ("math_asin", "MathF.Asin", MathValues.Asin),
        ("math_atan2", "MathF.Atan2", MathValues.Atan2),
        ("math_constants", "MathF.PI", MathValues.Constants),
        ("float_equals_hash", "float.Equals and float.GetHashCode", MathValues.FloatEqualsAndHash),
        ("double_equals_hash", "double.Equals and double.GetHashCode", MathValues.DoubleEqualsAndHash),
        ("float_to_int", "(int) of a float", MathValues.FloatToInt),
        ("double_to_float", "(float) of a double", MathValues.DoubleToFloat),
        ("fixed_random_source", "FixedRandomSource, whose NextInt overloads cast and clamp", RandomValues.FixedRandom),
        ("xoshiro", "Xoshiro128RandomSource from a seed, every method", RandomValues.Xoshiro),
        ("derive_seed", "Xoshiro128RandomSource.DeriveSeed", RandomValues.DeriveSeed),
        ("xml_read", "XmlSpecificationReader.TryRead over XDocument.Parse: the result, each entry cut after Gaia's words, and the tree", XmlValues.Read),
        ("xml_write", "XmlSpecificationWriter.Write of each tree XmlSpecificationReader reads, and the line it reports for each node", XmlValues.Write),
        ("xml_characters", "XmlConvert.IsStartNCNameChar, IsNCNameChar, IsXmlChar and IsXmlSurrogatePair", SpecificationValues.XmlCharacters),
        ("utf8_valid", "Utf8.ToUtf16 without replacement, the offset of the first byte it cannot read", SpecificationValues.Utf8Valid),
        ("format_hex", "int.ToString with the format X and a count of digits, in the invariant culture", SpecificationValues.Hex),
        ("array_sort", "Array.Sort of uint keys with int items", SpecificationValues.ArraySort),
        ("enum_names", "Enum.GetNames, Enum.GetValues and ToString, and EnumerationTable.Build of the enums named", SpecificationValues.EnumNames),
        ("parse_tuple", "ValueParsing.TryParseVector2, TryParseVector3 and TryParseRotation", SpecificationValues.ParseTuple),
        ("match_choice", "ValueParsing.TryMatchChoice", SpecificationValues.MatchChoice),
    };

    private static int Main(string[] args)
    {
        if (args.Length != 1)
        {
            Console.Error.WriteLine("Usage: DotNetValues <directory to write the golden files to>");
            return 1;
        }

        string directory = args[0];
        Directory.CreateDirectory(directory);

        foreach ((string name, string description, Action<GoldenFile> write) in Items)
        {
            GoldenFile file = new(name, description);
            write(file);
            File.WriteAllText(Path.Combine(directory, name + ".txt"), file.Text, new UTF8Encoding(false));
            Console.WriteLine($"{name}: {file.LineCount} lines");
        }

        return 0;
    }
}
