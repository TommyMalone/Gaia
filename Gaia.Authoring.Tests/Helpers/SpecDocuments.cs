using Gaia.Authoring.Documents;
using Gaia.Core.Factories;
using Gaia.Core.Specifications;

namespace Gaia.Authoring.Tests.Helpers;

/// <summary>
///     The helpers the specs of the authoring library share. They read a shipped file, as it is or with one piece
///     replaced, and open a document or read a text's root over a spec's sink. They find a node by its line, by one of its
///     attributes or by its Type, and list a set's registrations.
/// </summary>
/// <remarks>
///     The shipped files are read from the test output folder, where the test project copies them from the core
///     tests' Integration folder. The helpers hold no state, so each spec passes its own sink to Open and Read and its own
///     set to Registrations. What one test's open or read reports therefore reaches no other test's sink. Registrations
///     lists a set's types for the two specs that assert a write or a check registers nothing.
/// </remarks>
internal static class SpecDocuments
{
    /// <summary>Reads one of the shipped files from the test output folder.</summary>
    internal static string Shipped(string fileName)
    {
        return File.ReadAllText(Path.Combine(AppContext.BaseDirectory, fileName));
    }

    /// <summary>guard.xml with one piece replaced.</summary>
    internal static string GuardWith(string original, string replacement)
    {
        return WithOnePieceReplaced(Shipped("guard.xml"), original, replacement);
    }

    /// <summary>sniper.xml with one piece replaced.</summary>
    internal static string SniperWith(string original, string replacement)
    {
        return WithOnePieceReplaced(Shipped("sniper.xml"), original, replacement);
    }

    /// <summary>
    ///     The text with one piece replaced. The test fails unless the piece occurs in the text exactly once, so the
    ///     replacement lands on no other element.
    /// </summary>
    internal static string WithOnePieceReplaced(string text, string original, string replacement)
    {
        int first = text.IndexOf(original, StringComparison.Ordinal);
        int second = first < 0 ? -1 : text.IndexOf(original, first + 1, StringComparison.Ordinal);

        Assert.That(first >= 0 && second < 0, Is.True, $"the text holds {original} exactly once");

        return text.Replace(original, replacement);
    }

    /// <summary>Opens a document over a text, failing the test when the reader refuses the text.</summary>
    internal static AuthoringDocument Open(string text, RecordingLogSink logSink)
    {
        bool wasLoaded = AuthoringDocument.TryLoad(text, "authored.xml", logSink, out AuthoringDocument? document);

        Assert.That(wasLoaded, Is.True, string.Join("\n", logSink.Entries));

        return document!;
    }

    /// <summary>Reads a text and returns its root, failing the test when the reader refuses the text.</summary>
    internal static SpecificationNode Read(string text, string sourceDocumentName, RecordingLogSink logSink)
    {
        XmlSpecificationReader reader = new(logSink);
        bool wasRead = reader.TryRead(text, sourceDocumentName, out SpecificationNode? root);

        Assert.That(wasRead, Is.True, string.Join("\n", logSink.Entries));

        return root!;
    }

    /// <summary>The node and every node beneath it, in document order.</summary>
    internal static IEnumerable<SpecificationNode> Nodes(SpecificationNode node)
    {
        yield return node;

        foreach (SpecificationNode child in node.Children)
        {
            foreach (SpecificationNode descendant in Nodes(child))
            {
                yield return descendant;
            }
        }
    }

    /// <summary>The one node at or beneath the root that opens on the given line of the text it was read from.</summary>
    internal static SpecificationNode OnLine(SpecificationNode root, int line)
    {
        return Nodes(root).Single(node => node.LineNumber == line);
    }

    /// <summary>The one node at or beneath the root whose given attribute, or whose Type, holds exactly the given text.</summary>
    internal static SpecificationNode Carrying(SpecificationNode root, string attribute, string text)
    {
        // The reader keeps an element's Type on the node, apart from its other attributes.
        return Nodes(root).Single(node =>
        {
            if (attribute == "Type")
            {
                return node.TypeSpelling == text;
            }

            return node.TryGetString(attribute, out string read) && read == text;
        });
    }

    /// <summary>The one node at or beneath the root whose Type is spelled exactly as given.</summary>
    internal static SpecificationNode OfType(SpecificationNode root, string type)
    {
        return Carrying(root, "Type", type);
    }

    /// <summary>Each type the set's factories register, as its latest registration spells it, with its description.</summary>
    internal static List<(string Spelling, ComponentDescription? Description)> Registrations(FactorySet factories)
    {
        List<(string Spelling, ComponentDescription? Description)> registrations = new();

        foreach (ConceptualAbstraction abstraction in Enum.GetValues<ConceptualAbstraction>())
        {
            IComponentFactory factory = factories.Factory(abstraction);

            for (int index = 0; index < factory.Types.Count; index++)
            {
                factory.TryGetDescription(factory.Types[index], out ComponentDescription? description);
                registrations.Add((factory.TypeSpellings[index], description));
            }
        }

        return registrations;
    }
}
