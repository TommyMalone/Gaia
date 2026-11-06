using System;
using System.Collections.Generic;
using System.Globalization;
using Gaia.Authoring.Descriptions;
using Gaia.Authoring.Documents;
using Gaia.Core.Blackboards;
using Gaia.Core.Factories;
using Gaia.Core.Services.Log;
using Gaia.Core.Services.Random;
using Gaia.Core.Services.Time;
using Gaia.Core.Specifications;

namespace Gaia.Authoring.Problems
{
    /// <summary>
    ///     Checks a document by loading the text a save writes, over the host's factory set, and lists what the loader
    ///     reports.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         Every rule the check applies is one the loader applies when it loads a file. It writes the document through
    ///         <see cref="CanonicalWriter" />, so what it checks is what a save writes, and loads that text through a
    ///         <see cref="GaiaLoader" /> made for the one call. The load stops at the first element it refuses. Each component
    ///         that was building that element then reports that it failed to initialize, the nearest first. One mistake
    ///         therefore shows on its element and on each component enclosing it. Nothing after the refused element is built,
    ///         so a mistake later in the file is reported only once the first one is fixed.
    ///     </para>
    ///     <para>
    ///         A report about one element begins with "Line N,", where N is the line of the written text that the element
    ///         opens on. The writer hands back a line map, which names the line each of the document's own nodes opens on in
    ///         that text. The check looks N up in the map, and the node it finds is the problem's node. Any other report has
    ///         no node. The written text's lines can differ from the file's lines on disk until the file is first saved.
    ///     </para>
    ///     <para>
    ///         The document and the set are only read, so a check records no undo step, does not change
    ///         <see cref="AuthoringDocument.IsDirty" /> and registers nothing. Nothing is kept between calls. The one effect
    ///         beyond the call is on <see cref="Gaia.Core.Strings.AiStringTable.LogSink" />. The loader's constructor points
    ///         it at the loader's sink for the process, and the check puts it back before the call ends. Two checks at once
    ///         would each repoint it, so a host that checks from two threads has to take turns.
    ///     </para>
    /// </remarks>
    public static class DocumentValidator
    {
        /// <summary>The text a report that names its line opens with, before the number.</summary>
        private const string LinePrefix = "Line ";

        /// <summary>Lists every report the loader makes for the text a save writes for the document, in the order it made them.</summary>
        /// <remarks>
        ///     An exception a component's Init throws is not caught, since it is a fault in the game's component rather than
        ///     in the file. It reaches the caller as it was thrown, and the string table's sink is put back before it does.
        /// </remarks>
        /// <param name="document">The document to check, which is read and not changed.</param>
        /// <param name="factories">
        ///     The host's set, holding the built-in components and the game's own, which is read and not
        ///     changed.
        /// </param>
        /// <returns>The problems, each a warning or an error, or an empty list when the text loads with no report.</returns>
        public static IReadOnlyList<Problem> Validate(AuthoringDocument document, FactorySet factories)
        {
            string text = CanonicalWriter.Write(document, factories,
                out IReadOnlyDictionary<SpecificationNode, int> lineByNode);
            Dictionary<int, SpecificationNode> nodeByLine = new(lineByNode.Count);

            foreach (KeyValuePair<SpecificationNode, int> entry in lineByNode)
            {
                nodeByLine.Add(entry.Value, entry.Key);
            }

            CollectingLogSink logSink = new();

            // The loader's constructor points the string table's log sink, which the whole process shares, at the
            // collecting sink. Disposing the KeptStringTableSink when the block ends puts the host's sink back, whether
            // the load returns or a component's Init throws. The collecting sink is made before the block, so its
            // reports outlast it.
            using (new KeptStringTableSink())
            {
                ManualTimeSource timeSource = new();
                Xoshiro128RandomSource randomSource = new(0);
                GaiaLoader loader = new(factories, timeSource, randomSource, logSink);
                WorldBlackboard worldBlackboard = new();

                loader.TryLoadBrain(text, document.Root.SourceDocumentName, out _, worldBlackboard);
            }

            List<Problem> problems = new(logSink.Entries.Count);

            foreach ((LogSeverity severity, string message) in logSink.Entries)
            {
                Problem problem = new(severity, message, NodeNamed(message, nodeByLine));
                problems.Add(problem);
            }

            return problems;
        }

        /// <summary>
        ///     The node whose line the sentence's leading "Line N," names, or null when the sentence opens otherwise or no
        ///     node opens on that line. This is the one place the leading text is read.
        /// </summary>
        private static SpecificationNode? NodeNamed(string message, Dictionary<int, SpecificationNode> nodeByLine)
        {
            if (!message.StartsWith(LinePrefix, StringComparison.Ordinal))
            {
                return null;
            }

            int comma = message.IndexOf(',', LinePrefix.Length);

            if (comma < 0)
            {
                return null;
            }

            string digits = message.Substring(LinePrefix.Length, comma - LinePrefix.Length);

            if (!int.TryParse(digits, NumberStyles.None, CultureInfo.InvariantCulture, out int line))
            {
                return null;
            }

            nodeByLine.TryGetValue(line, out SpecificationNode? node);
            return node;
        }
    }
}
