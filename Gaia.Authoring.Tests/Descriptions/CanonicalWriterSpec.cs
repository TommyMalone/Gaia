using System.Text.RegularExpressions;
using Gaia.Authoring.Descriptions;
using Gaia.Authoring.Documents;
using Gaia.Authoring.Tests.Helpers;
using Gaia.Core.Considerations;
using Gaia.Core.Factories;
using Gaia.Core.Regions;
using Gaia.Core.Specifications;
using Gaia.Core.WeightFunctions;

namespace Gaia.Authoring.Tests.Descriptions;

/// <summary>
///     Covers <see cref="CanonicalWriter" />, the text a save writes for a document over a <see cref="FactorySet" />,
///     and that writing it leaves the document and its undo history as they were.
/// </summary>
/// <remarks>
///     <para>
///         Each test has a factory set of its own, the shipped set with two components registered on it. One is
///         <see cref="RecordAction" />, registered as Record, the type the shipped files' actions carry. Every element of
///         guard.xml and sniper.xml therefore resolves to its <see cref="ComponentDescription" />. The other is
///         <see cref="RegionHolderConsideration" />, the spec's own, registered as RegionHolder. The only two-part vectors
///         and rotations the shipped set describes are on regions and their corners, and no shipped component has a
///         <see cref="SlotDescription" /> for a region.
///     </para>
///     <para>
///         Every expected text is what <see cref="XmlSpecificationWriter" /> writes for the document as a save should
///         write it, so each comparison is of whole texts. The shipped files are read from the test output folder. A piece
///         of one is retyped only where it occurs in the file exactly once, so a change to the file fails the test rather
///         than retyping another element. A test that needs a type the set lacks retypes the Fight option's action of
///         guard.xml as NeverRegistered.
///     </para>
/// </remarks>
[TestFixture]
public class CanonicalWriterSpec
{
    [SetUp]
    public void MakeTheHostsSet()
    {
        _factories = new FactorySet();
        _logSink = new RecordingLogSink();
        List<string> selections = new();

        _factories.Actions.Register("Record", () => new RecordAction(selections), RecordAction.Description);
        _factories.Considerations.Register("RegionHolder", () => new RegionHolderConsideration(),
            RegionHolderConsideration.Description);
    }

    /// <summary>The Fight option's action in guard.xml.</summary>
    private const string FightAction = "<Action Type=\"Record\" Name=\"Fight\" Done=\"false\"/>";

    /// <summary>The attributes of the Patrol option's Tuning consideration in guard.xml.</summary>
    private const string TuningAttributes = "Addend=\"1\" Rank=\"0\"";

    private FactorySet _factories;
    private RecordingLogSink _logSink;

    [Test]
    public void WritesAnAddedAttributeInItsDescriptionsPlace()
    {
        // The inspector adds an attribute through the document's command, which puts it after the element's others.
        AuthoringDocument document = Open(Shipped("guard.xml"));
        document.SetAttribute(Carrying(document.Root, "Type", "Tuning"), "Multiplier", "0.5");

        string written = CanonicalWriter.Write(document, _factories);

        Assert.That(written,
            Is.EqualTo(CoreWriterText(GuardWith(TuningAttributes, "Addend=\"1\" Multiplier=\"0.5\" Rank=\"0\""))));
    }

    [Test]
    public void WritesAnAttributeAsItsDescriptionSpellsIt()
    {
        AuthoringDocument document = Open(GuardWith(TuningAttributes, "Addend=\"1\" rank=\"0\""));

        string written = CanonicalWriter.Write(document, _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(Shipped("guard.xml"))));
    }

    [Test]
    public void WritesAnUndescribedAttributeAfterTheDescribedOnes()
    {
        // Ranck and Multiplyer are misspellings the Tuning description does not name, typed before and after Addend.
        // Neither has a kind, so each value is written as typed.
        AuthoringDocument document = Open(GuardWith(TuningAttributes, "Ranck=\"0\" Addend=\"1\" Multiplyer=\"0.50\""));

        string written = CanonicalWriter.Write(document, _factories);

        Assert.That(written,
            Is.EqualTo(CoreWriterText(GuardWith(TuningAttributes, "Addend=\"1\" Ranck=\"0\" Multiplyer=\"0.50\""))));
    }

    [TestCase("guard.xml")]
    [TestCase("sniper.xml")]
    public void WritesACanonicalDocumentAsTheCoreWriterDoes(string fileName)
    {
        AuthoringDocument document = Open(Shipped(fileName));

        string written = CanonicalWriter.Write(document, _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(Shipped(fileName))));
    }

    [Test]
    public void ChangesNothingInTheDocument()
    {
        // The added Multiplier stands after Rank, out of the Tuning description's order, and the undone edit leaves a
        // step to redo. A write that reordered the tree, recorded a step or marked the document saved would change one
        // of the values asserted.
        AuthoringDocument document = Open(Shipped("guard.xml"));
        SpecificationNode tuning = Carrying(document.Root, "Type", "Tuning");
        document.SetAttribute(tuning, "Multiplier", "0.5");
        document.SetAttribute(tuning, "Addend", "2");
        document.Undo();
        string treeBeforeTheWrite = document.Write();

        CanonicalWriter.Write(document, _factories);
        CanonicalWriter.Write(document, _factories, out IReadOnlyDictionary<SpecificationNode, int> _);

        Assert.Multiple(() =>
        {
            Assert.That(tuning.AttributeSpellings, Is.EqualTo(new[] { "Addend", "Rank", "Multiplier" }));
            Assert.That(document.Write(), Is.EqualTo(treeBeforeTheWrite));
            Assert.That(document.CanUndo, Is.True);
            Assert.That(document.UndoLabel, Is.EqualTo("Set Multiplier"), "the added Multiplier is the step to undo");
            Assert.That(document.CanRedo, Is.True, "the undone edit is the step to redo");
            Assert.That(document.IsDirty, Is.True);
        });
    }

    [Test]
    public void UndoesOnlyTheDesignersEditAfterASave()
    {
        AuthoringDocument document = Open(Shipped("guard.xml"));
        document.SetAttribute(Carrying(document.Root, "Type", "Tuning"), "Multiplier", "0.5");
        string saved = CanonicalWriter.Write(document, _factories);
        document.MarkSaved();

        document.Undo();
        string writtenAfterTheUndo = CanonicalWriter.Write(document, _factories);
        bool isDirtyAfterTheUndo = document.IsDirty;
        document.Redo();

        Assert.Multiple(() =>
        {
            Assert.That(writtenAfterTheUndo, Is.EqualTo(CoreWriterText(Shipped("guard.xml"))),
                "the undo takes the Multiplier back out");
            Assert.That(isDirtyAfterTheUndo, Is.True);
            Assert.That(CanonicalWriter.Write(document, _factories), Is.EqualTo(saved), "the redo puts it back");
            Assert.That(document.IsDirty, Is.False);
        });
    }

    [Test]
    public void WritesTheAttributesOfAnUnknownTypeAsTyped()
    {
        // The attributes stand in neither the order nor the casing of the Record description the action had.
        string typed = GuardWith(FightAction, "<Action Type=\"NeverRegistered\" done=\"FALSE\" name=\"Fight\"/>");

        string written = CanonicalWriter.Write(Open(typed), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(typed)));
    }

    [Test]
    public void WritesAnElementNameAndTypeAsRegistered()
    {
        AuthoringDocument document =
            Open(GuardWith("<Consideration Type=\"Tuning\"", "<consideration Type=\"tuning\""));

        string written = CanonicalWriter.Write(document, _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(Shipped("guard.xml"))));
    }

    [Test]
    public void WritesAnUnknownTypeUnderItsTypedNames()
    {
        // The option's Action slot spells the name Action, so the lower-case name shows whether the slot's spelling
        // reached an element that resolved to no description.
        string typed = GuardWith(FightAction, "<action Type=\"NeverRegistered\" Name=\"Fight\" Done=\"false\"/>");

        string written = CanonicalWriter.Write(Open(typed), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(typed)));
    }

    [Test]
    public void WritesTheRootTypedInAnotherCasingAsBrain()
    {
        AuthoringDocument document = Open(Retyped(GuardWith("<Brain>", "<brain>"), "</Brain>", "</brain>"));

        string written = CanonicalWriter.Write(document, _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(Shipped("guard.xml"))));
    }

    [Test]
    public void WritesEverythingBeneathAnUnresolvedElementAsTyped()
    {
        // Each element beneath the action is one the shipped set describes, typed in another casing. Only the
        // undescribed action above them keeps them as typed.
        const string actionWithChildren = """
                                          <Action Type="NeverRegistered" Name="Fight" Done="false">
                                              <consideration Type="entityexists" variable="Threats">
                                                  <weightfunction Type="boolean">
                                                      <true rank="10.0"/>
                                                  </weightfunction>
                                              </consideration>
                                          </Action>
                                          """;
        string typed = GuardWith(FightAction, actionWithChildren);

        string written = CanonicalWriter.Write(Open(typed), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(typed)));
    }

    [Test]
    public void WritesATypeOnAnInlineElementAsTyped()
    {
        // No factory fills the True element's inline slot, so no spelling is registered for a Type on it. The
        // lower-case text tells a Type kept as typed from one written as the Constant weight function is.
        string typed = GuardWith("<True Rank=\"10\"/>", "<True Type=\"constant\" Rank=\"10\"/>");

        string written = CanonicalWriter.Write(Open(typed), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(typed)));
    }

    [Test]
    public void WritesTheSpellingOfTheLatestRegistration()
    {
        // The name's AiString keeps as its text whichever casing the string table met first, Record or record. The two
        // registrations spell the name in both casings. A spelling read from that text rather than from the latest
        // registration therefore differs from the expected text at one of the two writes.
        AuthoringDocument document = Open(Shipped("guard.xml"));
        List<string> selections = new();

        _factories.Actions.Register("record", () => new RecordAction(selections), RecordAction.Description);
        string writtenAfterTheLowerCase = CanonicalWriter.Write(document, _factories);
        _factories.Actions.Register("Record", () => new RecordAction(selections), RecordAction.Description);
        string writtenAfterTheCapital = CanonicalWriter.Write(document, _factories);

        Assert.Multiple(() =>
        {
            Assert.That(writtenAfterTheLowerCase,
                Is.EqualTo(CoreWriterText(Shipped("guard.xml").Replace("Type=\"Record\"", "Type=\"record\""))));
            Assert.That(writtenAfterTheCapital, Is.EqualTo(CoreWriterText(Shipped("guard.xml"))));
        });
    }

    [Test]
    public void WritesItsOwnTextBackUnchanged()
    {
        // Every rule that writes a name or a value in another text has something here to write. A rule whose output a
        // second write would change again fails the comparison.
        const string typed = """
                             <brain>
                                 <reasoner Type="dualutility">
                                     <option Type="considerationandaction" name="Fight">
                                         <consideration Type="tuning" rank="0" Ranck="1" addend="1.0"/>
                                         <Consideration Type="Group" booleanoperator="or"/>
                                         <Consideration Type="FloatVariable" Variable=" Range " Store="world">
                                             <missing Veto="True"/>
                                             <WeightFunction Type="FloatSequence">
                                                 <entry Threshold="1e-7" Rank="-0" Veto="FALSE"/>
                                                 <Entry Type="constant" ThresholdMax="3.4028235E+38"/>
                                             </WeightFunction>
                                         </Consideration>
                                         <Consideration Type="Distance">
                                             <From Type="Self"/>
                                             <To Type="position" Position="( 0,0,150 )"/>
                                         </Consideration>
                                         <Consideration Type="RegionHolder">
                                             <Region Type="rectangle" extents="(4,2.0)" Rotation="(0,270.0,0)"/>
                                         </Consideration>
                                         <Action Type="subreasoner" NothingEligibleCycleLimit="+5" Name="Aim">
                                             <Reasoner Type="Sequence"/>
                                         </Action>
                                         <Junk a="1.0"/>
                                     </option>
                                 </reasoner>
                             </brain>
                             """;
        string writtenOnce = CanonicalWriter.Write(Open(typed), _factories);

        string writtenTwice = CanonicalWriter.Write(Open(writtenOnce), _factories);

        Assert.Multiple(() =>
        {
            Assert.That(writtenOnce, Is.Not.EqualTo(CoreWriterText(typed)), "the first write respells the typed text");
            Assert.That(writtenTwice, Is.EqualTo(writtenOnce));
        });
    }

    [Test]
    public void MapsEachLineToTheDocumentsOwnNode()
    {
        AuthoringDocument document = Open(Shipped("guard.xml"));
        document.Write(out IReadOnlyDictionary<SpecificationNode, int> documentLineByNode);

        string written = CanonicalWriter.Write(document, _factories,
            out IReadOnlyDictionary<SpecificationNode, int> lineByNode);

        string[] lines = written.Split('\n');
        Assert.Multiple(() =>
        {
            Assert.That(written, Is.EqualTo(CanonicalWriter.Write(document, _factories)));
            Assert.That(lineByNode, Is.EquivalentTo(documentLineByNode));

            foreach (KeyValuePair<SpecificationNode, int> entry in lineByNode)
            {
                Assert.That(lines[entry.Value - 1], Does.Match($"^ *<{Regex.Escape(entry.Key.NameSpelling)}[ />]"),
                    $"line {entry.Value} opens the {entry.Key.NameSpelling} element");
            }
        });
    }

    [Test]
    public void WritesAnInlineElementNameAsItsSlotSpellsIt()
    {
        // No factory chooses the True element by a Type. A writer that respelled a name only beside a Type it found
        // registered would keep the lower-case true.
        AuthoringDocument document = Open(GuardWith("<True Rank=\"10\"/>", "<true Rank=\"10\"/>"));

        string written = CanonicalWriter.Write(document, _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(Shipped("guard.xml"))));
    }

    [Test]
    public void WritesANameAsEachDescriptionSpellsIt()
    {
        // Capitals and Smalls spell one attribute name and one slot name in two casings, and each element is typed in
        // the other's. A name's AiString keeps one text for both casings, whichever the string table met first. A
        // writer that took that text rather than each description's spelling writes one of the two wrong.
        _factories.Considerations.Register("Capitals", () => new RegionHolderConsideration(),
            SpelledDescription("Shade", "Swatch"));
        _factories.Considerations.Register("Smalls", () => new RegionHolderConsideration(),
            SpelledDescription("shade", "swatch"));
        const string typed = """
                             <Brain>
                                 <Reasoner Type="Sequence">
                                     <Option Type="ConsiderationAndAction">
                                         <Consideration Type="Capitals" shade="1">
                                             <swatch/>
                                         </Consideration>
                                         <Consideration Type="Smalls" Shade="1">
                                             <Swatch/>
                                         </Consideration>
                                     </Option>
                                 </Reasoner>
                             </Brain>
                             """;
        const string canonical = """
                                 <Brain>
                                     <Reasoner Type="Sequence">
                                         <Option Type="ConsiderationAndAction">
                                             <Consideration Type="Capitals" Shade="1">
                                                 <Swatch/>
                                             </Consideration>
                                             <Consideration Type="Smalls" shade="1">
                                                 <swatch/>
                                             </Consideration>
                                         </Option>
                                     </Reasoner>
                                 </Brain>
                                 """;

        string written = CanonicalWriter.Write(Open(typed), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(canonical)));
    }

    [Test]
    public void WritesARootOfAnotherNameAsTyped()
    {
        // The resolver describes a root only under the Brain's name, so the Mind root resolves to no description and
        // keeps its name. A writer that wrote every root as the Brain would replace it.
        string typed = Retyped(GuardWith("<Brain>", "<Mind>"), "</Brain>", "</Mind>");

        string written = CanonicalWriter.Write(Open(typed), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(typed)));
    }

    [Test]
    public void WritesATypeOnTheRootAsTyped()
    {
        // No factory builds the Brain, so no spelling is registered for a Type on it. The lower-case text tells a Type
        // kept as typed from one written as the DualUtility reasoner is.
        string typed = GuardWith("<Brain>", "<Brain Type=\"dualutility\">");

        string written = CanonicalWriter.Write(Open(typed), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(typed)));
    }

    [Test]
    public void WritesACommentAfterAnElementsLastChild()
    {
        // The reader keeps a comment after an element's last child apart from the comments above its children, and
        // neither shipped file holds one.
        string typed = GuardWith(FightAction, FightAction + "<!-- The last word on the Fight option. -->");

        string written = CanonicalWriter.Write(Open(typed), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(typed)));
    }

    [Test]
    public void RegistersNothingOnTheSet()
    {
        // The document names a type the set lacks, the one registration a writer could add to describe an element.
        AuthoringDocument document =
            Open(GuardWith(FightAction, "<Action Type=\"NeverRegistered\" Name=\"Fight\" Done=\"false\"/>"));
        List<(string Spelling, ComponentDescription? Description)> registeredBefore = Registrations();

        CanonicalWriter.Write(document, _factories);
        CanonicalWriter.Write(document, _factories, out IReadOnlyDictionary<SpecificationNode, int> _);

        Assert.That(Registrations(), Is.EqualTo(registeredBefore));
    }

    [Test]
    public void WritesATypeAsTheFactoryOfItsSlotSpellsIt()
    {
        // A game may register one name on two factories in two casings. The set here holds an action named tuning
        // beside the Tuning consideration, and a consideration named record beside the Record action. A spelling taken
        // from any factory but the slot's own therefore writes one of the two in the wrong casing, whichever factory is
        // searched first.
        List<string> selections = new();
        _factories.Actions.Register("tuning", () => new RecordAction(selections), RecordAction.Description);
        _factories.Considerations.Register("record", () => new RegionHolderConsideration(),
            RegionHolderConsideration.Description);
        AuthoringDocument document = Open(Shipped("guard.xml"));

        string written = CanonicalWriter.Write(document, _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(Shipped("guard.xml"))));
    }

    /// <summary>guard.xml with one piece retyped.</summary>
    private static string GuardWith(string original, string replacement)
    {
        return Retyped(Shipped("guard.xml"), original, replacement);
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
    private static string Retyped(string text, string original, string replacement)
    {
        int first = text.IndexOf(original, StringComparison.Ordinal);
        int second = first < 0 ? -1 : text.IndexOf(original, first + 1, StringComparison.Ordinal);

        Assert.That(first >= 0 && second < 0, Is.True, $"the text holds {original} exactly once");

        return text.Replace(original, replacement);
    }

    /// <summary>Opens a document over a text, failing the test when the reader refuses the text.</summary>
    private AuthoringDocument Open(string text)
    {
        bool wasLoaded = AuthoringDocument.TryLoad(text, "typed.xml", _logSink, out AuthoringDocument? document);

        Assert.That(wasLoaded, Is.True, string.Join("\n", _logSink.Entries));

        return document!;
    }

    /// <summary>Reads a text and returns its root, failing the test when the reader refuses the text.</summary>
    private SpecificationNode Read(string text)
    {
        XmlSpecificationReader reader = new(_logSink);
        bool wasRead = reader.TryRead(text, "written.xml", out SpecificationNode? root);

        Assert.That(wasRead, Is.True, string.Join("\n", _logSink.Entries));

        return root!;
    }

    /// <summary>The text <see cref="XmlSpecificationWriter" /> writes for the tree the given text holds.</summary>
    private string CoreWriterText(string text)
    {
        XmlSpecificationWriter writer = new();

        return writer.Write(Read(text));
    }

    /// <summary>The one node at or beneath the root whose given attribute, or whose Type, holds exactly the given text.</summary>
    private static SpecificationNode Carrying(SpecificationNode root, string attribute, string text)
    {
        // The reader keeps an element's Type on the node, apart from its other attributes.
        return Nodes(root).Single(node =>
            (attribute == "Type" ? node.TypeSpelling : node.TryGetString(attribute, out string read) ? read : null) ==
            text);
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
    private List<(string Spelling, ComponentDescription? Description)> Registrations()
    {
        List<(string Spelling, ComponentDescription? Description)> registrations = new();

        foreach (ConceptualAbstraction abstraction in Enum.GetValues<ConceptualAbstraction>())
        {
            IComponentFactory factory = _factories.Factory(abstraction);

            for (int index = 0; index < factory.Types.Count; index++)
            {
                factory.TryGetDescription(factory.Types[index], out ComponentDescription? description);
                registrations.Add((factory.TypeSpellings[index], description));
            }
        }

        return registrations;
    }

    /// <summary>
    ///     A consideration's description naming one attribute and one inline slot, each under the given spelling, for a
    ///     test that registers two such considerations under spellings that differ only in casing.
    /// </summary>
    private static ComponentDescription SpelledDescription(string attribute, string slot)
    {
        ComponentDescription inline = new("Holds nothing.", Array.Empty<AttributeDescription>(),
            Array.Empty<SlotDescription>());
        AttributeDescription[] attributes =
            { AttributeDescription.Optional(attribute, attribute, AttributeKind.String, null, "Names a shade.") };
        SlotDescription[] slots = { new(slot, slot, inline, 0, 1) };

        return new ComponentDescription(ConceptualAbstraction.Considerations, "Spells two names.", attributes, slots);
    }

    /// <summary>A consideration of the spec's own that holds one region and reports neutral values.</summary>
    private sealed class RegionHolderConsideration : ConsiderationBase
    {
        private static readonly DescriptionBuilder Builder = new(ConceptualAbstraction.Considerations,
            "Holds one region and reports neutral values.");

        /// <summary>Describes the Region child OnInit builds.</summary>
        private static readonly SlotDescription RegionSlot = Builder.Slot("Region", ConceptualAbstraction.Regions, 1,
            1);

        /// <summary>Describes the consideration for the spec that registers it.</summary>
        internal static readonly ComponentDescription Description = Builder.Build();

        /// <inheritdoc />
        public override void Calculate()
        {
            Weights = WeightValues.Neutral;
        }

        /// <summary>Builds the Region child, which the factory has already held to one.</summary>
        protected override bool OnInit(AiCreationData creationData)
        {
            foreach (SpecificationNode child in creationData.Node.Children)
            {
                if (!creationData.Factories.Regions.TryCreate(creationData.ForChild(child), out RegionBase? _))
                {
                    return false;
                }
            }

            return true;
        }
    }
}
