using Gaia.Core.Services.Log;
using Gaia.Core.Specifications;

namespace Gaia.Authoring.Problems
{
    /// <summary>One report about a document, made by the loader when it loaded the text a save writes.</summary>
    /// <remarks>
    ///     <see cref="DocumentValidator" /> makes one for each warning and error a load reports. A host reads problems
    ///     and makes none.
    /// </remarks>
    public sealed class Problem
    {
        /// <summary>Creates a problem from one report and the node its sentence names.</summary>
        internal Problem(LogSeverity severity, string message, SpecificationNode? node)
        {
            Severity = severity;
            Message = message;
            Node = node;
        }

        /// <summary>Whether the report is a warning or an error.</summary>
        public LogSeverity Severity { get; }

        /// <summary>The reporter's sentence unchanged, with its leading "Line N," where it has one.</summary>
        public string Message { get; }

        /// <summary>
        ///     The node of the document the sentence names. It is null when the sentence does not open with "Line N," or
        ///     names a line no node of the checked text opens on.
        /// </summary>
        public SpecificationNode? Node { get; }
    }
}
