using Gaia.Authoring.Descriptions;
using Gaia.Authoring.Documents;
using Gaia.Authoring.Problems;
using Gaia.Authoring.Tests.Helpers;
using Gaia.Core.Actions;
using Gaia.Core.Factories;
using Gaia.Core.Services.Log;
using Gaia.Core.Specifications;
using Gaia.Core.Strings;

namespace Gaia.Authoring.Tests.Problems;

/// <summary>
///     Covers <see cref="DocumentValidator" />, the problems a load of the text a save writes reports for a document,
///     each on the node its sentence names.
/// </summary>
/// <remarks>
///     <para>
///         Each test has a factory set of its own, the shipped set with <see cref="RecordAction" /> registered as
///         Record. Record is the type the shipped files' actions carry, so guard.xml and sniper.xml load with no report. A
///         test that needs a component of the spec's own registers it on that set. It gives the component to the Fight
///         option's action of guard.xml on line 15, or to the Hide option's action of sniper.xml on line 84. Each such
///         change is made on one line of the text before it is read, so every element stays on the line it holds in the
///         shipped file.
///     </para>
///     <para>
///         The loader repoints the string table's sink, which the whole process shares. The fixture therefore keeps that
///         sink before each test and puts it back after, whatever the test's check did with it.
///     </para>
/// </remarks>
[TestFixture]
public class ProblemsSpec
{
    [SetUp]
    public void MakeTheHostsSet()
    {
        _factories = new FactorySet();
        _logSink = new RecordingLogSink();
        _stringTableSinkBefore = AiStringTable.LogSink;
        List<string> selections = new();

        _factories.Actions.Register("Record", () => new RecordAction(selections), RecordAction.Description);
    }

    [TearDown]
    public void PutTheStringTablesSinkBack()
    {
        AiStringTable.LogSink = _stringTableSinkBefore;
    }

    /// <summary>The Fight option's action in guard.xml, on line 15.</summary>
    private const string FightAction = "<Action Type=\"Record\" Name=\"Fight\" Done=\"false\"/>";

    /// <summary>The Hide option's action in sniper.xml, on line 84.</summary>
    private const string HideAction = "<Action Type=\"Record\" Name=\"Hide\" Done=\"false\"/>";

    private FactorySet _factories;
    private RecordingLogSink _logSink;
    private ILogSink _stringTableSinkBefore;

    [Test]
    public void FindsNoProblemInTheGuard()
    {
        IReadOnlyList<Problem> problems = DocumentValidator.Validate(Open(Shipped("guard.xml")), _factories);

        Assert.That(Sentences(problems), Is.Empty);
    }

    [Test]
    public void FindsNoProblemInTheSniper()
    {
        IReadOnlyList<Problem> problems = DocumentValidator.Validate(Open(Shipped("sniper.xml")), _factories);

        Assert.That(Sentences(problems), Is.Empty);
    }

    [Test]
    public void PutsAnUnknownTypeOnItsElement()
    {
        // The load builds the Fight action before any other element whose type the set lacks. The Record actions
        // after it are never reached, since the load stops at its first refusal.
        AuthoringDocument document =
            Open(GuardWith(FightAction, "<Action Type=\"NeverRegistered\" Name=\"Fight\" Done=\"false\"/>"));

        IReadOnlyList<Problem> problems = DocumentValidator.Validate(document, _factories);

        AssertProblem(problems[0], LogSeverity.Error,
            "Line 15, the Action element's type NeverRegistered is not registered",
            OfType(document.Root, "NeverRegistered"));
    }

    [Test]
    public void PutsAMisspelledAttributeOnTheElementThatCarriesIt()
    {
        AuthoringDocument document = Open(GuardWith("Addend=\"1\" Rank=\"0\"", "Addend=\"1\" Ranck=\"0\""));

        IReadOnlyList<Problem> problems = DocumentValidator.Validate(document, _factories);

        AssertProblem(problems[0], LogSeverity.Error,
            "Line 47, the Consideration element does not take the Ranck attribute", OfType(document.Root, "Tuning"));
    }

    [Test]
    public void NamesAnElementAsASaveSpellsIt()
    {
        // The consideration is typed in lower case, which the loader accepts. The check loads the text a save writes,
        // which spells the element as its description does, so the sentence names the Consideration element.
        AuthoringDocument document = Open(GuardWith("<Consideration Type=\"Tuning\" Addend=\"1\" Rank=\"0\"/>",
            "<consideration Type=\"Tuning\" Addend=\"1\" Ranck=\"0\"/>"));

        IReadOnlyList<Problem> problems = DocumentValidator.Validate(document, _factories);

        AssertProblem(problems[0], LogSeverity.Error,
            "Line 47, the Consideration element does not take the Ranck attribute", OfType(document.Root, "Tuning"));
    }

    [Test]
    public void PutsEachEnclosingFailureOnItsOwnElement()
    {
        // The Tuning consideration's misspelled attribute fails the Patrol option that builds it, and the option fails
        // the reasoner. The Brain fails with its reasoner and writes no line of its own.
        AuthoringDocument document = Open(GuardWith("Addend=\"1\" Rank=\"0\"", "Addend=\"1\" Ranck=\"0\""));

        IReadOnlyList<Problem> problems = DocumentValidator.Validate(document, _factories);

        Assert.That(problems, Has.Count.EqualTo(3), string.Join("\n", Sentences(problems)));
        Assert.Multiple(() =>
        {
            AssertProblem(problems[0], LogSeverity.Error,
                "Line 47, the Consideration element does not take the Ranck attribute",
                OfType(document.Root, "Tuning"));
            AssertProblem(problems[1], LogSeverity.Error,
                "Line 44, the Option element's type ConsiderationAndAction failed to initialize",
                OnLine(document.Root, 44));
            AssertProblem(problems[2], LogSeverity.Error,
                "Line 2, the Reasoner element's type DualUtility failed to initialize",
                OfType(document.Root, "DualUtility"));
        });
    }

    [Test]
    public void PutsAMissingRequiredAttributeOnItsElement()
    {
        // The FloatVariable consideration's Init reports the missing Variable and returns false, and its factory then
        // reports the failed Init on the same element.
        AuthoringDocument document = Open(GuardWith("Type=\"FloatVariable\" Variable=\"SecondsSinceNoise\"",
            "Type=\"FloatVariable\""));
        SpecificationNode consideration = OnLine(document.Root, 19);

        IReadOnlyList<Problem> problems = DocumentValidator.Validate(document, _factories);

        Assert.That(problems, Has.Count.GreaterThanOrEqualTo(2), string.Join("\n", Sentences(problems)));
        Assert.Multiple(() =>
        {
            AssertProblem(problems[0], LogSeverity.Error,
                "Line 19, the Consideration element has no Variable attribute", consideration);
            AssertProblem(problems[1], LogSeverity.Error,
                "Line 19, the Consideration element's type FloatVariable failed to initialize", consideration);
        });
    }

    [Test]
    public void PutsTheErrorForAChildItsParentDoesNotTakeOnTheChild()
    {
        // The Tuning consideration takes no child. The writer puts the Extra child on the line after it.
        AuthoringDocument document = Open(GuardWith("<Consideration Type=\"Tuning\" Addend=\"1\" Rank=\"0\"/>",
            "<Consideration Type=\"Tuning\" Addend=\"1\" Rank=\"0\"><Extra/></Consideration>"));
        SpecificationNode extra = Nodes(document.Root).Single(node => node.NameSpelling == "Extra");

        IReadOnlyList<Problem> problems = DocumentValidator.Validate(document, _factories);

        AssertProblem(problems[0], LogSeverity.Error, "Line 48, the Consideration element does not take Extra elements",
            extra);
    }

    [Test]
    public void PutsAWarningThatNamesItsLineOnItsElement()
    {
        // The curve's second keyframe holds a multiplier below 0, which the load clamps and warns of.
        AuthoringDocument document = Open("""
                                          <Brain>
                                              <Reasoner Type="DualUtility">
                                                  <Option Type="ConsiderationAndAction" Name="Hold">
                                                      <Consideration Type="FloatVariable" Variable="Distance">
                                                          <WeightFunction Type="Curve">
                                                              <MultiplierCurve>
                                                                  <Keyframe Input="0" Value="1"/>
                                                                  <Keyframe Input="10" Value="-1"/>
                                                              </MultiplierCurve>
                                                          </WeightFunction>
                                                      </Consideration>
                                                      <Action Type="Record" Name="Hold"/>
                                                  </Option>
                                              </Reasoner>
                                          </Brain>
                                          """);

        IReadOnlyList<Problem> problems = DocumentValidator.Validate(document, _factories);

        Assert.That(problems, Has.Count.EqualTo(1), string.Join("\n", Sentences(problems)));
        AssertProblem(problems[0], LogSeverity.Warning,
            "Line 6, the MultiplierCurve element dips below 0 and will be clamped to 0",
            Nodes(document.Root).Single(node => node.NameSpelling == "MultiplierCurve"));
    }

    [Test]
    public void PutsTheSharedNameWarningOnTheSecondOption()
    {
        // The Alarm option is renamed Investigate, the name of the option before it. The reasoner writes the warning
        // only to a sink enabled for warnings.
        AuthoringDocument document = Open(GuardWith("<Option Type=\"ConsiderationAndAction\" Name=\"Alarm\">",
            "<Option Type=\"ConsiderationAndAction\" Name=\"Investigate\">"));
        SpecificationNode secondOption = OnLine(document.Root, 34);

        IReadOnlyList<Problem> problems = DocumentValidator.Validate(document, _factories);

        Assert.That(problems, Has.Count.EqualTo(1), string.Join("\n", Sentences(problems)));
        AssertProblem(problems[0], LogSeverity.Warning,
            "Line 34, the Option element shares the name Investigate with an earlier option, their log lines and records cannot be told apart",
            secondOption);
    }

    [TestCase("the Action element could not find its target")]
    [TestCase("Line 999, the Action element could not find its target")]
    [TestCase("Line of sight to the target is blocked")]
    [TestCase("Wave 12, the Action element found no free spawn point")]
    public void LeavesAReportThatNamesNoLineWithNoNode(string sentence)
    {
        // Each sentence stands for text a game's own component may write, and none points at an element of guard.xml.
        // Each misses in a different way, so each would catch a different mistake in placing a problem by its line.
        _factories.Actions.Register("Reporting", () => new ReportingAction(new[] { sentence }, false),
            ReportingAction.Description);
        AuthoringDocument document = Open(GuardWith(FightAction, "<Action Type=\"Reporting\" Name=\"Fight\"/>"));

        IReadOnlyList<Problem> problems = DocumentValidator.Validate(document, _factories);

        Assert.That(problems, Has.Count.GreaterThanOrEqualTo(2), string.Join("\n", Sentences(problems)));
        Assert.Multiple(() =>
        {
            AssertProblem(problems[0], LogSeverity.Error, sentence, null);
            AssertProblem(problems[1], LogSeverity.Error,
                "Line 15, the Action element's type Reporting failed to initialize",
                OfType(document.Root, "Reporting"));
        });
    }

    [Test]
    public void ListsNoMessageAComponentWritesFromItsInit()
    {
        // The Fight action writes a message through the creation data's sink. LogMessage writes without asking whether
        // the sink takes messages, and the sink the check gives the loader drops it, so a message is never a problem.
        _factories.Actions.Register("Messaging", () => new MessagingAction(), MessagingAction.Description);
        AuthoringDocument document = Open(GuardWith(FightAction, "<Action Type=\"Messaging\" Name=\"Fight\"/>"));

        IReadOnlyList<Problem> problems = DocumentValidator.Validate(document, _factories);

        Assert.That(Sentences(problems), Is.Empty);
    }

    [Test]
    public void LoadsAWorldStoreWithoutAProblem()
    {
        AuthoringDocument document = Open(GuardWith("Variable=\"SecondsSinceNoise\"",
            "Variable=\"SecondsSinceNoise\" Store=\"World\""));

        IReadOnlyList<Problem> problems = DocumentValidator.Validate(document, _factories);

        Assert.That(Sentences(problems), Is.Empty);
    }

    [Test]
    public void ChecksTheTreeAsItStandsAfterAnEdit()
    {
        AuthoringDocument document = Open(Shipped("guard.xml"));
        SpecificationNode tuning = OfType(document.Root, "Tuning");
        DocumentValidator.Validate(document, _factories);
        document.SetAttribute(tuning, "Ranck", "0");

        IReadOnlyList<Problem> problems = DocumentValidator.Validate(document, _factories);

        Assert.That(problems, Is.Not.Empty);
        AssertProblem(problems[0], LogSeverity.Error,
            "Line 47, the Consideration element does not take the Ranck attribute", tuning);
    }

    [Test]
    public void PutsAProblemOnANodeAddedAfterTheFileWasOpened()
    {
        // The added consideration has no line in the opened file. The written text puts it on line 7, where the
        // opened file holds a comment, and every element after it stands a line lower than in the file.
        AuthoringDocument document = Open(Shipped("guard.xml"));
        SpecificationNode added = document.AddChild(OnLine(document.Root, 6), "Consideration", "NeverRegistered", 0);

        IReadOnlyList<Problem> problems = DocumentValidator.Validate(document, _factories);

        Assert.That(problems, Is.Not.Empty);
        AssertProblem(problems[0], LogSeverity.Error,
            "Line 7, the Consideration element's type NeverRegistered is not registered", added);
    }

    [Test]
    public void MapsEveryNodeToTheLineTheWriterPutItOn()
    {
        // The Hide action reports one sentence for every line of the written text and loads. A line an element of
        // the written text opens on belongs to the document's node in the same place in document order. Every other
        // line, a comment's or a closing tag's, belongs to no node.
        AuthoringDocument document = Open(SniperWith(HideAction, "<Action Type=\"Reporting\" Name=\"Hide\"/>"));
        string written = CanonicalWriterText(document);
        List<string> sentences = new();
        int lineCount = written.Split('\n').Length;

        for (int line = 1; line <= lineCount; line++)
        {
            sentences.Add($"Line {line}, the Action element reports line {line}");
        }

        _factories.Actions.Register("Reporting", () => new ReportingAction(sentences, true),
            ReportingAction.Description);
        SpecificationNode?[] nodeByLine = new SpecificationNode?[lineCount + 1];
        List<SpecificationNode> writtenNodes = Nodes(Read(written)).ToList();
        List<SpecificationNode> documentNodes = Nodes(document.Root).ToList();

        for (int index = 0; index < writtenNodes.Count; index++)
        {
            nodeByLine[writtenNodes[index].LineNumber] = documentNodes[index];
        }

        IReadOnlyList<Problem> problems = DocumentValidator.Validate(document, _factories);

        Assert.That(problems, Has.Count.EqualTo(lineCount), string.Join("\n", Sentences(problems)));
        Assert.Multiple(() =>
        {
            for (int line = 1; line <= lineCount; line++)
            {
                Assert.That(problems[line - 1].Node, Is.SameAs(nodeByLine[line]), $"the problem naming line {line}");
            }
        });
    }

    [Test]
    public void ChangesNothingInTheDocumentOrTheSet()
    {
        // The set here is the shipped set alone, which lacks Record. The check therefore meets an unknown type, the
        // one thing a check could register a component for. The added Multiplier stands after Rank, out of the Tuning
        // description's order, and the undone edit leaves a step to redo.
        FactorySet shippedSet = new();
        AuthoringDocument document = Open(Shipped("guard.xml"));
        SpecificationNode tuning = OfType(document.Root, "Tuning");
        document.SetAttribute(tuning, "Multiplier", "0.5");
        document.SetAttribute(tuning, "Addend", "2");
        document.Undo();
        string treeBeforeTheCheck = document.Write();
        List<(string Spelling, ComponentDescription? Description)> registeredBefore = Registrations(shippedSet);

        DocumentValidator.Validate(document, shippedSet);

        Assert.Multiple(() =>
        {
            Assert.That(tuning.AttributeSpellings, Is.EqualTo(new[] { "Addend", "Rank", "Multiplier" }));
            Assert.That(document.Write(), Is.EqualTo(treeBeforeTheCheck));
            Assert.That(document.CanUndo, Is.True);
            Assert.That(document.UndoLabel, Is.EqualTo("Set Multiplier"), "the added Multiplier is the step to undo");
            Assert.That(document.CanRedo, Is.True, "the undone edit is the step to redo");
            Assert.That(document.IsDirty, Is.True);
            Assert.That(Registrations(shippedSet), Is.EqualTo(registeredBefore));
        });
    }

    [Test]
    public void WritesNothingToTheHostsSink()
    {
        // The document's nodes report through the sink the document was opened over. A writer that tested the value
        // through the node's reader would write an error there on each check.
        AuthoringDocument document = Open(GuardWith("<False Veto=\"true\"/>", "<False Veto=\"ture\"/>"));
        SpecificationNode falseNode = Nodes(document.Root).Single(node => node.NameSpelling == "False");

        IReadOnlyList<Problem> firstCheck = DocumentValidator.Validate(document, _factories);
        IReadOnlyList<Problem> secondCheck = DocumentValidator.Validate(document, _factories);

        Assert.Multiple(() =>
        {
            Assert.That(_logSink.Entries, Is.Empty);
            Assert.That(firstCheck.Count(problem => problem.Node == falseNode), Is.EqualTo(1),
                string.Join("\n", Sentences(firstCheck)));
            AssertProblem(firstCheck[0], LogSeverity.Error,
                "Line 12, the False element's Veto is not true or false, it reads \"ture\"", falseNode);
            Assert.That(Sentences(secondCheck), Is.EqualTo(Sentences(firstCheck)));
        });
    }

    [Test]
    public void LeavesTheStringTablesSinkAsItFoundIt()
    {
        RecordingLogSink hostsSink = new();
        AiStringTable.LogSink = hostsSink;

        DocumentValidator.Validate(Open(Shipped("guard.xml")), _factories);

        Assert.That(AiStringTable.LogSink, Is.SameAs(hostsSink));
    }

    [Test]
    public void LeavesTheStringTablesSinkAsItFoundItWhenAComponentThrows()
    {
        RecordingLogSink hostsSink = new();
        AiStringTable.LogSink = hostsSink;
        _factories.Actions.Register("Throwing", () => new ThrowingAction(), ThrowingAction.Description);
        AuthoringDocument document = Open(GuardWith(FightAction, "<Action Type=\"Throwing\" Name=\"Fight\"/>"));

        InvalidOperationException? thrown =
            Assert.Throws<InvalidOperationException>(() => DocumentValidator.Validate(document, _factories));

        Assert.Multiple(() =>
        {
            Assert.That(thrown?.Message, Is.EqualTo(ThrowingAction.Message));
            Assert.That(AiStringTable.LogSink, Is.SameAs(hostsSink));
        });
    }

    /// <summary>Asserts a problem's severity, its sentence and the node it is on, which is null for no node.</summary>
    private static void AssertProblem(Problem problem, LogSeverity severity, string message, SpecificationNode? node)
    {
        Assert.Multiple(() =>
        {
            Assert.That(problem.Message, Is.EqualTo(message));
            Assert.That(problem.Severity, Is.EqualTo(severity), $"the severity of \"{message}\"");
            Assert.That(problem.Node, Is.SameAs(node), $"the node of \"{message}\"");
        });
    }

    /// <summary>Each problem as one line of its severity and its sentence, for an assertion's message.</summary>
    private static List<string> Sentences(IEnumerable<Problem> problems)
    {
        return problems.Select(problem => $"{problem.Severity} {problem.Message}").ToList();
    }

    /// <summary>The text a save writes for the document over the spec's set.</summary>
    private string CanonicalWriterText(AuthoringDocument document)
    {
        return CanonicalWriter.Write(document, _factories);
    }

    /// <summary>guard.xml with one piece replaced.</summary>
    private static string GuardWith(string original, string replacement)
    {
        return WithOnePieceReplaced(Shipped("guard.xml"), original, replacement);
    }

    /// <summary>sniper.xml with one piece replaced.</summary>
    private static string SniperWith(string original, string replacement)
    {
        return WithOnePieceReplaced(Shipped("sniper.xml"), original, replacement);
    }

    /// <summary>Reads one of the shipped files from the test output folder.</summary>
    private static string Shipped(string fileName)
    {
        return File.ReadAllText(Path.Combine(AppContext.BaseDirectory, fileName));
    }

    /// <summary>
    ///     The text with one piece replaced. The test fails unless the piece occurs in the text exactly once, so the
    ///     replacement lands on no other element.
    /// </summary>
    private static string WithOnePieceReplaced(string text, string original, string replacement)
    {
        int first = text.IndexOf(original, StringComparison.Ordinal);
        int second = first < 0 ? -1 : text.IndexOf(original, first + 1, StringComparison.Ordinal);

        Assert.That(first >= 0 && second < 0, Is.True, $"the text holds {original} exactly once");

        return text.Replace(original, replacement);
    }

    /// <summary>Opens a document over a text, failing the test when the reader refuses the text.</summary>
    private AuthoringDocument Open(string text)
    {
        bool wasLoaded = AuthoringDocument.TryLoad(text, "authored.xml", _logSink, out AuthoringDocument? document);

        Assert.That(wasLoaded, Is.True, string.Join("\n", _logSink.Entries));

        return document!;
    }

    /// <summary>Reads a text and returns its root, failing the test when the reader refuses the text.</summary>
    private SpecificationNode Read(string text)
    {
        RecordingLogSink readerSink = new();
        XmlSpecificationReader reader = new(readerSink);
        bool wasRead = reader.TryRead(text, "written.xml", out SpecificationNode? root);

        Assert.That(wasRead, Is.True, string.Join("\n", readerSink.Entries));

        return root!;
    }

    /// <summary>The one node at or beneath the root whose Type is spelled exactly as given.</summary>
    private static SpecificationNode OfType(SpecificationNode root, string type)
    {
        return Nodes(root).Single(node => node.TypeSpelling == type);
    }

    /// <summary>
    ///     The one node at or beneath the root that opens on the given line of the text it was read from. Every text read
    ///     here is laid out one element to a line, as the writer lays it out, so the line is the one the check names too.
    /// </summary>
    private static SpecificationNode OnLine(SpecificationNode root, int line)
    {
        return Nodes(root).Single(node => node.LineNumber == line);
    }

    /// <summary>The node and every node beneath it, in document order.</summary>
    private static IEnumerable<SpecificationNode> Nodes(SpecificationNode node)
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

    /// <summary>Each type the set's factories register, as its latest registration spells it, with its description.</summary>
    private static List<(string Spelling, ComponentDescription? Description)> Registrations(FactorySet factories)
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

    /// <summary>An action of the spec's own whose Init writes a message, as a game's component that logs its loading does.</summary>
    private sealed class MessagingAction : ActionBase
    {
        /// <summary>Describes the action, which takes only its Name.</summary>
        internal static readonly ComponentDescription Description =
            new DescriptionBuilder(ConceptualAbstraction.Actions, "Writes a message from its Init.").Add(NameAttribute)
                .Build();

        /// <inheritdoc />
        public override bool IsDone => true;

        /// <summary>Writes one message through the creation data's sink and loads.</summary>
        protected override bool OnInit(AiCreationData creationData)
        {
            creationData.LogSink.LogMessage(creationData.LogChannel, "the Fight action loaded");
            return true;
        }
    }

    /// <summary>An action of the spec's own whose Init reports each sentence it was given as an error.</summary>
    private sealed class ReportingAction : ActionBase
    {
        /// <summary>Describes the action, which takes only its Name.</summary>
        internal static readonly ComponentDescription Description =
            new DescriptionBuilder(ConceptualAbstraction.Actions, "Reports the sentences it was given.")
                .Add(NameAttribute).Build();

        private readonly bool _initSucceeds;
        private readonly IReadOnlyList<string> _sentences;

        /// <summary>Creates an action whose Init reports the sentences and then answers initSucceeds.</summary>
        internal ReportingAction(IReadOnlyList<string> sentences, bool initSucceeds)
        {
            _sentences = sentences;
            _initSucceeds = initSucceeds;
        }

        /// <inheritdoc />
        public override bool IsDone => true;

        /// <summary>Reports each sentence through the creation data, as a game's component reports what it refuses.</summary>
        protected override bool OnInit(AiCreationData creationData)
        {
            foreach (string sentence in _sentences)
            {
                creationData.ReportError(sentence);
            }

            return _initSucceeds;
        }
    }

    /// <summary>An action of the spec's own whose Init throws, as a game's component with a bug in it does.</summary>
    private sealed class ThrowingAction : ActionBase
    {
        /// <summary>The message of the exception Init throws.</summary>
        internal const string Message = "The spec's action throws from its Init.";

        /// <summary>Describes the action, which takes only its Name.</summary>
        internal static readonly ComponentDescription Description =
            new DescriptionBuilder(ConceptualAbstraction.Actions, "Throws from its Init.").Add(NameAttribute).Build();

        /// <inheritdoc />
        public override bool IsDone => true;

        /// <summary>Throws.</summary>
        protected override bool OnInit(AiCreationData creationData)
        {
            throw new InvalidOperationException(Message);
        }
    }
}
