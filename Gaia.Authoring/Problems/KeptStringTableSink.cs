using System;
using Gaia.Core.Factories;
using Gaia.Core.Services.Log;
using Gaia.Core.Strings;

namespace Gaia.Authoring.Problems
{
    /// <summary>Keeps the string table's sink when it is made, and puts that sink back when it is disposed.</summary>
    /// <remarks>
    ///     The constructor of <see cref="GaiaLoader" /> points <see cref="AiStringTable.LogSink" />, which the whole
    ///     process shares, at the loader's own sink. A feature of the tool that makes a loader for one call makes one of these
    ///     in a <c>using</c> block around the loader. The host's sink is then back once the block ends, whether by a return or
    ///     by an exception a component's Init threw.
    /// </remarks>
    internal sealed class KeptStringTableSink : IDisposable
    {
        private readonly ILogSink _kept;

        /// <summary>Keeps the string table's sink as it stands.</summary>
        public KeptStringTableSink()
        {
            _kept = AiStringTable.LogSink;
        }

        /// <summary>Puts the kept sink back as the string table's sink.</summary>
        public void Dispose()
        {
            AiStringTable.LogSink = _kept;
        }
    }
}
