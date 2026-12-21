using Gaia.Core.Services.Log;
using Gaia.Core.Specifications;
using Gaia.Core.Strings;

namespace Gaia.Core.Reference.DotNetValues;

/// <summary>
///     Documents read by Gaia's XmlSpecificationReader over XDocument.Parse, and trees written by XmlSpecificationWriter,
///     for the C++ reader and writer, which parse with pugixml and refuse the rest of what .NET refuses themselves.
/// </summary>
/// <remarks>
///     A read gives whether it succeeded, every entry it logged, and the tree. An entry that carries the parser's sentence
///     is cut after Gaia's words, since the C++ gives pugixml's description there, so the line and Gaia's words are what is
///     compared.
/// </remarks>
internal static class XmlValues
{
    private const string SourceName = "doc.xml";

    /// <summary>The documents read by hand: refusals, line endings, a byte order mark, comments, entities, nesting and casings.</summary>
    private static readonly string[] HandDocuments =
    {
        // Accepted documents and the trees they give.
        "<Option Type=\"ConsiderationAndAction\" Name=\"Snipe\">\n    <!-- The marketplace kill zone. -->\n    <Region Type=\"Circle\" Origin=\"(0, 0, 150)\" Radius=\"40\"/>\n    <Action Type=\"Pause\" Duration=\"2\"/>\n</Option>",
        "<a/>",
        "<a></a>",
        "  \n <a/>  \n",
        "<?xml version=\"1.0\"?><a/>",
        "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<a/>",
        "<?xml version='1.0' encoding='bogus' standalone='yes'?>\n<a/>",
        "<?xml version=\"1.0\" standalone=\"no\" ?>\n<a/>",
        "<!-- top -->\n<!-- second -->\n<a>\n  <!-- lead -->\n  <b/>\n  <!-- trail -->\n</a>\n<!-- after -->\n",
        "<a><!--x--><!--y--></a>",
        "<a>\n<!--a-\n--></a>",
        "<a><!----><b/></a>",
        "<a>\r\n  <b c=\"1\"/>\r\n  <d/>\r\n</a>",
        "<a>\r  <b c=\"1\"/>\r  <d/>\r</a>",
        "<a>\n\r\n\r<b/>\n\n</a>",
        "<a v=\"x\r\ny\" w=\"a\tb\" t=\"&#xA;&#9;&#13;\"/>",
        "<a v=\"&amp;&lt;&gt;&quot;&apos;&#65;&#x42;&#x10000;\"/>",
        "<a>  stray  </a>",
        "<a>\n  <b/>\n  oops\n</a>",
        "<a>x<!--c-->y</a>",
        "<a><![CDATA[ cdata ]]></a>",
        "<a><![CDATA[\n]]><b/></a>",
        "<a>&amp; &#x41;</a>",
        "<a><?pi data?><b/></a>",
        "<?pi before?><a/><?pi after?>",
        "<Region type=\"Circle\" Radius=\"4\"/>",
        "<rEGION Type=\"cIRCLE\" rADIUS=\"4\"/>",
        "<XMLNS Xmlns=\"urn:x\"/>",
        "<a Type=\"\"/>",
        "<a TYPE=\"x\" b=\"1\" B2=\"2\" c=\"3\"/>",
        "<\u00E9l\u00E8ve \u00E2ge=\"\u65E5\u672C\"/>",
        "<a v=\"\U0001F642\">\U0001F642</a>",
        "<a v=\"\uFEFF\"/>",
        "<a.b-c_d e.f=\"1\"/>",
        "<_a/>",
        "<a xml:lang=\"en\"/>",
        "<a xml:space=\"preserve\"/>",
        "<xml:a/>",
        "<a xmlns:xml=\"http://www.w3.org/XML/1998/namespace\"/>",
        "<a>\n<b>\n<c>\n<d>\n<e>\n<f>\n<g>\n<h/>\n</g>\n</f>\n</e>\n</d>\n</c>\n</b>\n</a>",
        "<a\n  b=\"1\"\n  c=\"2\"\n/>",
        "<a\r\n  b=\"1\"\r\n  c=\"2\"\r\n/>",
        "<a>\n  <!-- one -->\n  <!-- two -->\n  <b/>\n  <c/>\n  <!-- three -->\n</a>",
        "<a b = '1' c\t=\t\"2\"/>",
        "<a/ >",

        // Refused by the parser.
        "",
        "   ",
        "\n\n<!-- A brain is yet to be written here. -->",
        "<?xml version=\"1.0\"?>",
        "<Option>",
        "<a>\n",
        "<a>\n<b>\n</a>",
        "<a></b>",
        "<a>\n</a>\n</b>",
        "\uFEFF<a/>",
        "\n\uFEFF<a/>",
        "<a/><b/>",
        "<a/>\n\n<b/>",
        "x<a/>",
        "<a/>\n  x",
        "\n<![CDATA[x]]><a/>",
        "<a b=\"1\" b=\"2\"/>",
        "<a\n b=\"1\"\n b=\"2\"/>",
        "<a>&bogus;</a>",
        "<a>\n\n&bogus;</a>",
        "<a v=\"&bogus;\"/>",
        "<a v=\"&#0;\"/>",
        "<a v=\"&#xD800;\"/>",
        "<a>&#x110000;</a>",
        "<a>&#xFFFE;</a>",
        "<a>& b</a>",
        "<a>&amp</a>",
        "<a>&#x41</a>",
        "<a>&#X41;</a>",
        "<p:a/>",
        "<a p:b=\"1\"/>",
        "<a>\n<p:b/>\n</a>",
        "<a xmlns:p=\"\"/>",
        "<a xmlns:xmlns=\"urn:x\"/>",
        "<a xmlns:xml=\"urn:x\"/>",
        "<a xmlns:p=\"http://www.w3.org/XML/1998/namespace\"/>",
        "<a xmlns=\"http://www.w3.org/2000/xmlns/\"/>",
        "<a xmlns:p=\"urn:p\" xmlns:q=\"urn:p\" p:b=\"1\" q:b=\"2\"/>",
        "<a xml:space=\"wrong\"/>",
        "<xmlns:a/>",
        "<a:b:c xmlns:a=\"urn:a\"/>",
        "<a:/>",
        "<:a/>",
        "<a><!--a--b--></a>",
        "<a>\n<!--a--->\n</a>",
        "<a><!-- never closed </a>",
        "<a>\n<![CDATA[ never closed\n</a>",
        "<a>\n<?pi never closed\n</a>",
        "<a>]]></a>",
        "<a>\n x ]]> y</a>",
        "<a v=\"<\"/>",
        "<a v=\"1\n<\"/>",
        "<a v=\"1/>",
        "<a v=\"1\"\nw=\"2\"x=\"3\"/>",
        "<a\u0001/>",
        "<a>\n\u0001</a>",
        "<a v=\"\u0008\"/>",
        "<a>\uFFFE</a>",
        "<a>\n\n\uFFFF</a>",
        "<a>\0</a>",
        "<a\u00D7/>",
        "<a b\u00D7=\"1\"/>",
        "<1a/>",
        "<a 1b=\"1\"/>",
        "<-a/>",
        "<a\uD800\uDC00/>",
        "<a b\uD800\uDC00=\"1\"/>",
        "  <?xml version=\"1.0\"?><a/>",
        "\n<?xml version=\"1.0\"?><a/>",
        "<?xml version=\"1.1\"?><a/>",
        "<?xml encoding=\"utf-8\"?><a/>",
        "<?xml version=\"1.0\" standalone=\"maybe\"?><a/>",
        "<?xml version=\"1.0\" bogus=\"1\"?><a/>",
        "<?xml version=\"1.0\" standalone=\"yes\" encoding=\"utf-8\"?><a/>",
        "<?XML version=\"1.0\"?><a/>",
        "<a><?xml version=\"1.0\"?></a>",
        "<a><?XmL x?></a>",
        "<a/><?xml version=\"1.0\"?>",
        "<a><?p:q x?></a>",
        "<a>\n<b>\n</c>\n</a>",
        "<a b>",
        "<a b=>",
        "<a b=1/>",
        "< a/>",
        "<a>\n</ a>",
        "<a>\n<!DOCTYPE a>\n</a>",
        "<!doctype a><a/>",
        "<a>\n<!bogus>\n</a>",
        "<a></a >",
        "<a></a\n>",
        "<",
        "<a",
        "<a/",
        "<a>x",
        "<a v=\"1\"",

        // Document types.
        "<!DOCTYPE Brain [<!ATTLIST Entry Veto CDATA \"true\">]>\n<Brain>\n    <Entry/>\n</Brain>",
        "\n\n<!DOCTYPE a [\n<!ENTITY e \"x\">\n]>\n<a>&e;</a>",
        "<?xml version=\"1.0\"?>\n  <!DOCTYPE a>\n<a/>",
        "<!DOCTYPE\na>\n<a/>",
        "<!-- c -->\n<!DOCTYPE a>\n<a/>",
        "<a/>\n<!DOCTYPE a>",
        "<!DOCTYPE a>\n<!DOCTYPE a>\n<a/>",
        "<!DOCTYPE a [<!ENTITY e \"v\">]><a v=\"&e;\"/>",
        "<!DOCTYPE a [<!ENTITY e \"v\">]>\n<a v=\"&f;\"/>",
        "<!DOCTYPE a [<!ENTITY % p \"v\">]>\n<a>&p;</a>",
        "<!DOCTYPE a SYSTEM \"a.dtd\">\n<a/>",

        // Refused by Gaia after the parse.
        "<Region Radius=\"4\" radius=\"5\"/>",
        "<Option>\n    <Region Radius=\"4\" radius=\"5\"/>\n</Option>",
        "<Region Type=\"Circle\" type=\"Sphere\"/>",
        "<Option>\n    <Region Type=\"Circle\" type=\"Sphere\"/>\n</Option>",
        "<Region xmlns=\"urn:x\"><Origin/></Region>",
        "<Region xmlns:p=\"urn:p\"/>",
        "<Brain xmlns:p=\"urn:p\">\n    <Region p:Radius=\"4\"/>\n</Brain>",
        "<Brain xmlns:p=\"urn:p\">\n    <p:Region Radius=\"4\"/>\n</Brain>",
        "<Region xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" xsi:type=\"Circle\"/>",
        "<Brain><xmlns/></Brain>",
        "<Brain xmlns=\"urn:x\">\n    <Region Radius=\"4\" radius=\"5\"/>\n    <Region Height=\"4\" HEIGHT=\"5\"/>\n</Brain>",
        "<a xml:lang=\"en\" xml:space=\"default\"/>",
        "<xml:a>\n<b/>\n</xml:a>",
        "<a xmlns=\"\"/>",
        "<a xmlns:p=\"urn:p\"><b xmlns:p=\"urn:q\" p:c=\"1\"/></a>",
        "<a>\n<b Type=\"x\" TYPE=\"y\" c=\"1\" C=\"2\"/>\n<!-- kept? -->\n<d/>\n</a>",
        "<a>\n<b c=\"1\" C=\"2\">\n<!-- under refused -->\n<d e=\"1\" E=\"2\"/>\n</b>\n<!-- lead lost -->\n<f/>\n</a>",
        "<a>\n<xmlns/>\n<!-- after refused -->\n</a>",

        // Attributes whose names differ only in casing beyond Latin-1, which the C# compares through AiString, lowering
        // each code unit: refused where lowering joins them, and read where it does not, as for the dotted capital I, the
        // final sigma, the micro sign and Deseret, beyond U+FFFF.
        "<a v\u212Aelvin=\"1\" vkelvin=\"2\"/>",
        "<a v\u03A3=\"1\" v\u03C3=\"2\"/>",
        "<a v\u03C2=\"1\" v\u03C3=\"2\"/>",
        "<a v\u1E9E=\"1\" v\u00DF=\"2\"/>",
        "<a v\u0130=\"1\" vi=\"2\"/>",
        "<a v\u00B5=\"1\" v\u03BC=\"2\"/>",
        "<a v\u0100=\"1\" v\u0101=\"2\"/>",
        "<a v\u0410=\"1\" v\u0430=\"2\"/>",
        "<a v\u13A0=\"1\" v\uAB70=\"2\"/>",
        "<a v\u1C90=\"1\" v\u10D0=\"2\"/>",
        "<a v\U00010400=\"1\" v\U00010428=\"2\"/>",
        "<\u0391 v=\"1\">\n<\u03B1 V=\"2\" \u0101=\"3\" \u0100=\"4\"/>\n</\u0391>",
    };

    /// <summary>The documents random lines start from, before tokens are put into them.</summary>
    private static readonly string[] Templates =
    {
        "<Option Type=\"A\" Name=\"Snipe\">\n    <!-- kill zone -->\n    <Region Type=\"Circle\" Origin=\"(0, 0, 150)\" Radius=\"40\"/>\n    <Action Type=\"Pause\" Duration=\"2\"/>\n</Option>\n",
        "<?xml version=\"1.0\" encoding=\"utf-8\"?>\r\n<!-- top -->\r\n<Brain>\r\n  <a x='1' y=\"&amp;&lt;&#x41;\">text</a>\r\n  <b><![CDATA[c]]></b>\r\n</Brain>\r\n<!-- after -->\r\n",
        "<a xmlns:p=\"urn:p\"><p:b p:c=\"1\"/><?pi data?></a>",
        "<!DOCTYPE a [\n<!ENTITY e \"x\">\n]>\n<a v=\"&e;\">&e;</a>",
        "<r>\r<s t=\"1\"\r\nu=\"2\"/>\r</r>",
        "<a>\n  <b c=\"1\" d=\"2\">\n    <e/>\n  </b>\n  <!-- x -->\n</a>",
        "<?xml version=\"1.0\" standalone=\"yes\"?>\n<!DOCTYPE a PUBLIC \"p\" \"s\" [\n<!ELEMENT a (b|c)*>\n<!ATTLIST a k CDATA #IMPLIED m (x|y) \"x\">\n<!NOTATION n SYSTEM \"n\">\n<!-- d -->\n<?pi d?>\n%p;\n]>\n<a/>",
        "<a xmlns:p=\"urn:p\" xml:lang=\"en\">\r\n\t<b p:c=\"&#x9;&lt;\" d='&quot;'/>\r\n\t<c xmlns=\"\"><!-- c --></c>\r\n</a>",
        "<a><b><c><d><e><f/></e></d></c></b><!--t--><![CDATA[x]]>y&#10;</a>",
    };

    /// <summary>The tokens random lines are made of, and put into the templates.</summary>
    /// <remarks>
    ///     The names are ones no spec uses, since the C++ specs share one AiStringTable with this check, and the table keeps
    ///     the casing a name is first registered in.
    /// </remarks>
    private static readonly byte[][] Tokens = NumberReading.Tokens(
        "<va", "<vb", "<vp:va", ">", "/>", "</va>", "</vb>", "</vp:va>", " ", "\n", "\r\n", "\r", "\t", "vx=\"1\"",
        " vX=\"2\"", " type=\"t\"", " Type=\"u\"", " xmlns=\"u\"", " xmlns:vp=\"u\"", " xmlns:vp=\"\"", " vp:vx=\"1\"",
        " xml:space=\"x\"",
        "<!--c-->", "<!--", "-->", "--", "-", "&amp;", "&e;", "&#x41;", "&#0;", "&#xD800;", "&", ";", "<![CDATA[z]]>",
        "]]>", "<?pi x?>", "<?xml version=\"1.0\"?>", "<?xml?>", "<!DOCTYPE a>", "<!DOCTYPE a [<!ENTITY e \"v\">]>",
        "\uFEFF", "\u0001", "\u00E9", "\u00D7", "\U0001F642", "'", "\"", "=", "<", ":", "text", "xmlns", "\uFFFE",
        "<!ELEMENT a ANY>", "<!ATTLIST a b CDATA #IMPLIED>", "%p;", "<!ENTITY % p \"x\">", " SYSTEM \"s\"", "#PCDATA", "(",
        ")", "|", " xml:lang=\"e\"", " xmlns:xml=\"x\"", "&lt;", "&#10;", "\u00B7", "\u0300", ".", "_", "0", "?>", "]",
        "[", "!", "/");

    private const int RandomLines = 6000;

    public static void Read(GoldenFile file)
    {
        for (int index = 0; index < HandDocuments.Length; index++)
        {
            file.Line($"hand.{index}", new[] { Field.Text(Field.Utf8(HandDocuments[index])) },
                ReadOutputs(HandDocuments[index]));
        }

        SplitMix64 random = new(201);

        for (int index = 0; index < RandomLines; index++)
        {
            byte[] document = RandomDocument(random, index);
            file.Line($"random.{index}", new[] { Field.Text(document) }, ReadOutputs(Field.Decode(document)));
        }
    }

    public static void Write(GoldenFile file)
    {
        for (int index = 0; index < HandDocuments.Length; index++)
        {
            file.Line($"hand.{index}", new[] { Field.Text(Field.Utf8(HandDocuments[index])) },
                WriteOutputs(HandDocuments[index]));
        }

        SplitMix64 random = new(202);

        for (int index = 0; index < RandomLines; index++)
        {
            byte[] document = RandomDocument(random, index);
            file.Line($"random.{index}", new[] { Field.Text(document) }, WriteOutputs(Field.Decode(document)));
        }
    }

    /// <summary>
    ///     A soup of tokens on even lines, and on odd lines a template with one to three tokens put in at offsets drawn
    ///     from its length. The templates are ASCII, so no offset splits a character.
    /// </summary>
    private static byte[] RandomDocument(SplitMix64 random, int index)
    {
        if (index % 2 == 0)
        {
            return random.Tokens(Tokens, 1, 12);
        }

        List<byte> document = new(Field.Utf8(Templates[(int)random.Below((uint)Templates.Length)]));
        uint insertions = 1 + random.Below(3);

        for (uint insertion = 0; insertion < insertions; insertion++)
        {
            byte[] token = Tokens[(int)random.Below((uint)Tokens.Length)];
            int offset = (int)random.Below((uint)document.Count + 1);

            // A token put inside another token's bytes would split a character, so the offset moves back to a
            // character's start.
            while (offset > 0 && offset < document.Count && (document[offset] & 0xC0) == 0x80)
            {
                offset--;
            }

            document.InsertRange(offset, token);
        }

        return document.ToArray();
    }

    private static string[] ReadOutputs(string text)
    {
        RecordingSink sink = new();
        XmlSpecificationReader reader = new(sink);
        bool wasRead = reader.TryRead(text, SourceName, out SpecificationNode? root);
        List<string> outputs = new() { Field.Bool(wasRead), Field.Int(sink.Entries.Count) };

        foreach (string entry in sink.Entries)
        {
            outputs.Add(Field.Text(Field.Utf8(GaiasWords(entry))));
        }

        if (root != null)
        {
            Dump(root, 0, outputs);
        }

        return outputs.ToArray();
    }

    private static string[] WriteOutputs(string text)
    {
        XmlSpecificationReader reader = new(new RecordingSink());

        if (!reader.TryRead(text, SourceName, out SpecificationNode? root))
        {
            return new[] { "refused" };
        }

        string written = new XmlSpecificationWriter().Write(root!, out IReadOnlyDictionary<SpecificationNode, int> lineByNode);
        List<string> outputs = new() { Field.Text(Field.Utf8(written)) };
        Lines(root!, lineByNode, outputs);
        return outputs.ToArray();
    }

    /// <summary>An entry cut after Gaia's words when it carries the parser's sentence.</summary>
    private static string GaiasWords(string entry)
    {
        const string parsed = "could not be parsed.";
        int at = entry.IndexOf(parsed, StringComparison.Ordinal);
        return at < 0 ? entry : entry.Substring(0, at + parsed.Length);
    }

    /// <summary>The tree, node by node in document order: name, type, line, whether it has a parent, attributes and comments.</summary>
    private static void Dump(SpecificationNode node, int depth, List<string> outputs)
    {
        outputs.Add(Field.Text(Field.Utf8(
            $"node:{depth}:{node.NameSpelling}:{node.TypeSpelling}:{node.LineNumber}:{(node.Parent == null ? 0 : 1)}")));

        for (int index = 0; index < node.AttributeSpellings.Count; index++)
        {
            outputs.Add(Field.Text(Field.Utf8($"attr:{node.AttributeSpellings[index]}:{node.AttributeTextAt(index)}")));
        }

        foreach (string comment in node.LeadingComments)
        {
            outputs.Add(Field.Text(Field.Utf8($"lead:{comment}")));
        }

        foreach (string comment in node.TrailingComments)
        {
            outputs.Add(Field.Text(Field.Utf8($"trail:{comment}")));
        }

        foreach (SpecificationNode child in node.Children)
        {
            Dump(child, depth + 1, outputs);
        }
    }

    /// <summary>The line the writer reported for each node, in document order.</summary>
    private static void Lines(SpecificationNode node, IReadOnlyDictionary<SpecificationNode, int> lineByNode,
        List<string> outputs)
    {
        outputs.Add(Field.Int(lineByNode[node]));

        foreach (SpecificationNode child in node.Children)
        {
            Lines(child, lineByNode, outputs);
        }
    }

    /// <summary>Every entry logged, as severity, channel and message.</summary>
    private sealed class RecordingSink : ILogSink
    {
        public List<string> Entries { get; } = new();

        public bool IsEnabled(LogSeverity severity)
        {
            return true;
        }

        public void Write(LogSeverity severity, AiString channel, string message)
        {
            Entries.Add($"{severity} {channel.Text} {message}");
        }
    }
}
