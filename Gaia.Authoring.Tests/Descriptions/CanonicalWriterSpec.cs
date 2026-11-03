using System.Text.RegularExpressions;
using Gaia.Authoring.Descriptions;
using Gaia.Authoring.Documents;
using Gaia.Authoring.Tests.Helpers;
using Gaia.Core.Actions;
using Gaia.Core.Considerations;
using Gaia.Core.Factories;
using Gaia.Core.Regions;
using Gaia.Core.Spatial;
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
///         write it, so each comparison is of whole texts. A test that writes a value in another text also reads the
///         written value back through the node's reader for the attribute's <see cref="AttributeKind" />. It compares the
///         reading with what the authored value reads as. The shipped files are read from the test output folder. A piece
///         of one is replaced only where it occurs in the file exactly once, so a change to the file fails the test rather
///         than replacing a piece of another element. A test that needs a type the set lacks gives the Fight option's
///         action of guard.xml the Type NeverRegistered.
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
        // Ranck and Multiplyer are misspellings the Tuning description does not name, authored before and after Addend.
        // Neither has a kind, so each value is written as it stands in the file, and 0.50 keeps the zero a float drops.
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
    public void WritesTheAttributesOfAnUnknownTypeAsAuthored()
    {
        // The attributes stand in neither the order nor the casing of the Record description the action had. FALSE is
        // a boolean a described element would have written in lower case.
        string authored = GuardWith(FightAction, "<Action Type=\"NeverRegistered\" done=\"FALSE\" name=\"Fight\"/>");

        string written = CanonicalWriter.Write(Open(authored), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(authored)));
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
    public void WritesAnUnknownTypeUnderItsAuthoredNames()
    {
        // The option's Action slot spells the name Action, so the lower-case name shows whether the slot's spelling
        // reached an element that resolved to no description.
        string authored = GuardWith(FightAction, "<action Type=\"NeverRegistered\" Name=\"Fight\" Done=\"false\"/>");

        string written = CanonicalWriter.Write(Open(authored), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(authored)));
    }

    [Test]
    public void WritesTheRootAuthoredInAnotherCasingAsBrain()
    {
        AuthoringDocument document =
            Open(WithOnePieceReplaced(GuardWith("<Brain>", "<brain>"), "</Brain>", "</brain>"));

        string written = CanonicalWriter.Write(document, _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(Shipped("guard.xml"))));
    }

    [Test]
    public void WritesEverythingBeneathAnUnresolvedElementAsAuthored()
    {
        // Each element beneath the action is one the shipped set describes, authored in another casing and with a float
        // in another text. Only the undescribed action above them keeps them as they stand in the file.
        const string actionWithChildren = """
                                          <Action Type="NeverRegistered" Name="Fight" Done="false">
                                              <consideration Type="entityexists" variable="Threats">
                                                  <weightfunction Type="boolean">
                                                      <true rank="10.0"/>
                                                  </weightfunction>
                                              </consideration>
                                          </Action>
                                          """;
        string authored = GuardWith(FightAction, actionWithChildren);

        string written = CanonicalWriter.Write(Open(authored), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(authored)));
    }

    [Test]
    public void WritesATypeOnAnInlineElementAsAuthored()
    {
        // No factory fills the True element's inline slot, so no spelling is registered for a Type on it. The
        // lower-case text tells a Type left as authored from one written as the Constant weight function is.
        string authored = GuardWith("<True Rank=\"10\"/>", "<True Type=\"constant\" Rank=\"10\"/>");

        string written = CanonicalWriter.Write(Open(authored), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(authored)));
    }

    [Test]
    public void WritesABooleanInLowerCase()
    {
        // True and FALSE, since a bool's own ToString writes True and False.
        string authored = GuardWith("<False Veto=\"true\"/>", "<False Veto=\"True\"/>");
        AuthoringDocument document = Open(WithOnePieceReplaced(authored, "Name=\"Investigate\" Done=\"false\"",
            "Name=\"Investigate\" Done=\"FALSE\""));

        string written = CanonicalWriter.Write(document, _factories);

        Assert.Multiple(() =>
        {
            Assert.That(written, Is.EqualTo(CoreWriterText(Shipped("guard.xml"))));
            AssertReadsAsAuthored(Carrying(document.Root, "Veto", "True"), written,
                (SpecificationNode node, out bool value) => node.ReadBool("Veto", out value));
            AssertReadsAsAuthored(Carrying(document.Root, "Done", "FALSE"), written,
                (SpecificationNode node, out bool value) => node.ReadBool("Done", out value));
        });
    }

    [Test]
    public void WritesAnEnumerationAsItsChoiceIsSpelled()
    {
        AuthoringDocument document = Open(SniperWithSubreasoner("DoneWhen=\"reasonerdone\""));

        string written = CanonicalWriter.Write(document, _factories);

        Assert.Multiple(() =>
        {
            Assert.That(written, Is.EqualTo(CoreWriterText(SniperWithSubreasoner("DoneWhen=\"ReasonerDone\""))));
            AssertReadsAsAuthored(Carrying(document.Root, "Type", "Subreasoner"), written,
                (SpecificationNode node, out SubreasonerCompletion value) =>
                    node.ReadEnumeration("DoneWhen", out value));
        });
    }

    [Test]
    public void KeepsAValueThatDoesNotParseUnchanged()
    {
        // A boolean, a float, an enumeration and an integer are authored so that none reads as its kind.
        // WritesATupleWithTheWrongCountOfPartsAsAuthored holds the tuples that do not read as their kinds. The written
        // text holds each of the four unchanged, for the loader to report when the file is loaded.
        string authored = WithOnePieceReplaced(Shipped("sniper.xml"), "<Entry Threshold=\"50\" Veto=\"true\"/>",
            "<Entry Threshold=\"50,5\" Veto=\"ture\"/>");
        authored = WithOnePieceReplaced(authored, "Name=\"TakeTheShot\">",
            "Name=\"TakeTheShot\" DoneWhen=\"Never\" NothingEligibleCycleLimit=\"1.5\">");

        string written = CanonicalWriter.Write(Open(authored), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(authored)));
    }

    [Test]
    public void ReportsNothingForAValueThatDoesNotParse()
    {
        string authored = GuardWith("<False Veto=\"true\"/>", "<False Veto=\"ture\"/>");
        string expected = CoreWriterText(authored);
        AuthoringDocument document = Open(authored);
        int entriesBeforeTheWrite = _logSink.Entries.Count;

        string written = CanonicalWriter.Write(document, _factories);
        CanonicalWriter.Write(document, _factories, out IReadOnlyDictionary<SpecificationNode, int> _);

        Assert.Multiple(() =>
        {
            Assert.That(entriesBeforeTheWrite, Is.EqualTo(0), "reading the text reports nothing");
            Assert.That(_logSink.Entries, Is.Empty);
            Assert.That(written, Is.EqualTo(expected));
        });
    }

    [TestCase("+5", "5")]
    [TestCase("007", "7")]
    [TestCase(" 10 ", "10")]
    public void ReprintsAnIntegerFromItsValue(string authored, string reprinted)
    {
        AssertSubreasonerLimitWrittenAs(authored, reprinted);
    }

    [Test]
    public void KeepsAnIntegersMinusSign()
    {
        AssertSubreasonerLimitWrittenAs("-5", "-5");
    }

    [TestCase("1.0", "1")]
    [TestCase(".5", "0.5")]
    [TestCase("0.50", "0.5")]
    public void WritesAFloatInItsShortestText(string authored, string shortest)
    {
        AssertRankRetentionFactorWrittenAs(authored, shortest);
    }

    [TestCase("1e3", "1000")]
    [TestCase("1e-7", "0.0000001")]
    [TestCase("1e20", "100000000000000000000")]
    public void WritesAFloatAuthoredWithAnExponentInPlainDigits(string authored, string plain)
    {
        // The runtime's shortest text for 1e3 is 1000. For 1e-7 and 1e20 it is 1E-07 and 1E+20, which the writer
        // expands by moving the decimal point by the exponent.
        AssertRankRetentionFactorWrittenAs(authored, plain);
    }

    [TestCase("-0")]
    [TestCase("-0.0")]
    public void WritesANegativeZeroAsZero(string authored)
    {
        AssertRankRetentionFactorWrittenAs(authored, "0");
    }

    [TestCase("1.0000001", "1.0000001")]
    [TestCase("16777217", "16777216")]
    [TestCase("0.1000000001", "0.1")]
    [TestCase("3.4028235E+38", "340282350000000000000000000000000000000")]
    public void WritesAwkwardFloatsSoTheyReadBackTheSame(string authored, string written)
    {
        // The value 1.0000001 needs eight significant digits to read back as itself. The values 16777217 and
        // 0.1000000001 hold more digits than a float, and each loads as the float written. The value 3.4028235E+38 is
        // the largest float.
        AssertRankRetentionFactorWrittenAs(authored, written);
    }

    [TestCase("( 0,0,150 )")]
    [TestCase("(0,0,150.0)")]
    public void WritesAVectorWithOneSpaceAfterEachComma(string authored)
    {
        AuthoringDocument document = Open(WithOnePieceReplaced(Shipped("sniper.xml"), "Position=\"(0, 0, 150)\"",
            $"Position=\"{authored}\""));

        string written = CanonicalWriter.Write(document, _factories);

        Assert.Multiple(() =>
        {
            Assert.That(written, Is.EqualTo(CoreWriterText(Shipped("sniper.xml"))));
            AssertReadsAsAuthored(Carrying(document.Root, "Type", "Position"), written,
                (SpecificationNode node, out Vector3 value) => node.ReadVector3("Position", out value));
        });
    }

    [Test]
    public void WritesATwoPartVectorWithOneSpaceAfterTheComma()
    {
        AuthoringDocument document = Open(BrainWithRectangle("Extents=\"(4,2.0)\""));

        string written = CanonicalWriter.Write(document, _factories);

        Assert.Multiple(() =>
        {
            Assert.That(written, Is.EqualTo(CoreWriterText(BrainWithRectangle("Extents=\"(4, 2)\""))));
            AssertReadsAsAuthored(Carrying(document.Root, "Type", "Rectangle"), written,
                (SpecificationNode node, out Vector2 value) => node.ReadVector2("Extents", out value));
        });
    }

    [Test]
    public void WritesARotationAsTheAnglesAuthored()
    {
        // A Rotation reports its yaw between -180 and 180 degrees, so angles rebuilt from the turn a yaw of 270 makes
        // differ from the angles authored.
        AuthoringDocument document = Open(BrainWithRectangle("Rotation=\"(0,270.0,0)\" Extents=\"(4, 2)\""));
        float rebuiltYaw = Rotation.FromEulerAngles(0f, 270f, 0f).ToEulerAngles().Y;

        string written = CanonicalWriter.Write(document, _factories);

        Assert.Multiple(() =>
        {
            Assert.That(rebuiltYaw, Is.Not.EqualTo(270f), "a Rotation reports a yaw of 270 degrees as another angle");
            Assert.That(written,
                Is.EqualTo(CoreWriterText(BrainWithRectangle("Rotation=\"(0, 270, 0)\" Extents=\"(4, 2)\""))));
            AssertReadsAsAuthored(Carrying(document.Root, "Type", "Rectangle"), written,
                (SpecificationNode node, out Rotation value) => node.ReadRotation("Rotation", out value));
        });
    }

    [Test]
    public void WritesATupleWithTheWrongCountOfPartsAsAuthored()
    {
        // The two-part Extents has three parts, the Rotation two angles and the three-part Position two parts. Each is
        // authored without the spaces a tuple that reads as its kind is written with.
        string rectangle = BrainWithRectangle("Rotation=\"(0,270)\" Extents=\"(4,2,0)\"");
        string sniper = WithOnePieceReplaced(Shipped("sniper.xml"), "Position=\"(0, 0, 150)\"", "Position=\"(0,150)\"");

        string writtenRectangle = CanonicalWriter.Write(Open(rectangle), _factories);
        string writtenSniper = CanonicalWriter.Write(Open(sniper), _factories);

        Assert.Multiple(() =>
        {
            Assert.That(writtenRectangle, Is.EqualTo(CoreWriterText(rectangle)));
            Assert.That(writtenSniper, Is.EqualTo(CoreWriterText(sniper)));
        });
    }

    [Test]
    public void WritesAStringAsAuthored()
    {
        // A name with a trailing space names another option to the brain, and a variable name with spaces around it
        // names another value on the store.
        string authored = GuardWith("<Option Type=\"ConsiderationAndAction\" Name=\"Fight\">",
            "<Option Type=\"ConsiderationAndAction\" Name=\"Fight \">");
        authored = WithOnePieceReplaced(authored, "Variable=\"Threats\"", "Variable=\" Threats \"");

        string written = CanonicalWriter.Write(Open(authored), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(authored)));
    }

    [Test]
    public void KeepsAValueSetToItsDefault()
    {
        // The Tuning description's default for Multiplier is 1, as it is for the Addend guard.xml already writes.
        string authored = GuardWith(TuningAttributes, "Addend=\"1\" Multiplier=\"1\" Rank=\"0\"");

        string written = CanonicalWriter.Write(Open(authored), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(authored)));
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
        const string authored = """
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
        string writtenOnce = CanonicalWriter.Write(Open(authored), _factories);

        string writtenTwice = CanonicalWriter.Write(Open(writtenOnce), _factories);

        Assert.Multiple(() =>
        {
            Assert.That(writtenOnce, Is.Not.EqualTo(CoreWriterText(authored)),
                "the first write respells the authored text");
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
        // Capitals and Smalls spell one attribute name and one slot name in two casings, and each element is authored
        // in the other's. A name's AiString keeps one text for both casings, whichever the string table met first. A
        // writer that took that text rather than each description's spelling writes one of the two wrong.
        _factories.Considerations.Register("Capitals", () => new RegionHolderConsideration(),
            SpelledDescription("Shade", "Swatch"));
        _factories.Considerations.Register("Smalls", () => new RegionHolderConsideration(),
            SpelledDescription("shade", "swatch"));
        const string authored = """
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

        string written = CanonicalWriter.Write(Open(authored), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(canonical)));
    }

    [Test]
    public void WritesARootOfAnotherNameAsAuthored()
    {
        // The resolver describes a root only under the Brain's name, so the Mind root resolves to no description and
        // keeps its name. A writer that wrote every root as the Brain would replace it.
        string authored = WithOnePieceReplaced(GuardWith("<Brain>", "<Mind>"), "</Brain>", "</Mind>");

        string written = CanonicalWriter.Write(Open(authored), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(authored)));
    }

    [Test]
    public void WritesATypeOnTheRootAsAuthored()
    {
        // No factory builds the Brain, so no spelling is registered for a Type on it. The lower-case text tells a Type
        // left as authored from one written as the DualUtility reasoner is.
        string authored = GuardWith("<Brain>", "<Brain Type=\"dualutility\">");

        string written = CanonicalWriter.Write(Open(authored), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(authored)));
    }

    [Test]
    public void WritesACommentAfterAnElementsLastChild()
    {
        // The reader keeps a comment after an element's last child apart from the comments above its children, and
        // neither shipped file holds one.
        string authored = GuardWith(FightAction, FightAction + "<!-- The last word on the Fight option. -->");

        string written = CanonicalWriter.Write(Open(authored), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(authored)));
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

    [TestCase("-0.50", "-0.5")]
    [TestCase("-1e-7", "-0.0000001")]
    [TestCase("-1e20", "-100000000000000000000")]
    public void KeepsAFloatsMinusSign(string authored, string written)
    {
        // The runtime writes -0.50 with no exponent, and -1e-7 and -1e20 with one. The expansion to plain digits puts
        // zeros before the digit of -1e-7 and after the digit of -1e20.
        AssertRankRetentionFactorWrittenAs(authored, written);
    }

    [Test]
    public void WritesEachPartOfATupleAsAFloatIsWritten()
    {
        // The runtime writes the parts of the three tuples as 1E+09, 1E-05 and -0. Each tuple's parts are equal, so a
        // part written in the runtime's text changes the text whatever its place.
        AuthoringDocument document =
            Open(BrainWithRectangle("Origin=\"(1e9,1e9,1e9)\" Rotation=\"(1e-5,1e-5,1e-5)\" Extents=\"(-0,-0)\""));
        string expected = BrainWithRectangle("Origin=\"(1000000000, 1000000000, 1000000000)\" " +
                                             "Rotation=\"(0.00001, 0.00001, 0.00001)\" Extents=\"(0, 0)\"");
        SpecificationNode rectangle = Carrying(document.Root, "Type", "Rectangle");

        string written = CanonicalWriter.Write(document, _factories);

        Assert.Multiple(() =>
        {
            Assert.That(written, Is.EqualTo(CoreWriterText(expected)));
            AssertReadsAsAuthored(rectangle, written,
                (SpecificationNode node, out Vector3 value) => node.ReadVector3("Origin", out value));
            AssertReadsAsAuthored(rectangle, written,
                (SpecificationNode node, out Rotation value) => node.ReadRotation("Rotation", out value));
            AssertReadsAsAuthored(rectangle, written,
                (SpecificationNode node, out Vector2 value) => node.ReadVector2("Extents", out value));
        });
    }

    [Test]
    public void WritesEachPartOfATupleInThePlaceItWasAuthored()
    {
        // The parts of each tuple differ from one another, so a part written in another's place changes the text.
        AuthoringDocument document =
            Open(BrainWithRectangle("Origin=\"(1,2.0,3)\" Rotation=\"(10,20.0,30)\" Extents=\"(4, 2)\""));
        string expected = BrainWithRectangle("Origin=\"(1, 2, 3)\" Rotation=\"(10, 20, 30)\" Extents=\"(4, 2)\"");
        SpecificationNode rectangle = Carrying(document.Root, "Type", "Rectangle");

        string written = CanonicalWriter.Write(document, _factories);

        Assert.Multiple(() =>
        {
            Assert.That(written, Is.EqualTo(CoreWriterText(expected)));
            AssertReadsAsAuthored(rectangle, written,
                (SpecificationNode node, out Vector3 value) => node.ReadVector3("Origin", out value));
            AssertReadsAsAuthored(rectangle, written,
                (SpecificationNode node, out Rotation value) => node.ReadRotation("Rotation", out value));
        });
    }

    [Test]
    public void WritesAnEnumerationWithNoChoicesAsAuthored()
    {
        // AttributeDescription.Optional gives the Mode Enumeration no choices, so no text the Mode holds matches one.
        AttributeDescription[] attributes =
            { AttributeDescription.Optional("Mode", "Mode", AttributeKind.Enumeration, null, "Names a mode.") };
        ComponentDescription unlisted = new(ConceptualAbstraction.Considerations, "Lists no choices.", attributes,
            Array.Empty<SlotDescription>());
        _factories.Considerations.Register("Unlisted", () => new RegionHolderConsideration(), unlisted);
        const string authored = """
                                <Brain>
                                    <Reasoner Type="Sequence">
                                        <Option Type="ConsiderationAndAction">
                                            <Consideration Type="Unlisted" Mode="first"/>
                                        </Option>
                                    </Reasoner>
                                </Brain>
                                """;

        string written = CanonicalWriter.Write(Open(authored), _factories);

        Assert.That(written, Is.EqualTo(CoreWriterText(authored)));
    }

    [Test]
    [SetCulture("sv-SE")]
    public void WritesEveryNumberInTheInvariantCulture()
    {
        // The Swedish culture writes a decimal comma and a minus sign that is not a hyphen, and the reader takes
        // neither.
        AssertRankRetentionFactorWrittenAs("-0.50", "-0.5");
        AssertSubreasonerLimitWrittenAs("-5", "-5");
    }

    [TestCase("0.000015", "0.000015")]
    [TestCase("2.5e-7", "0.00000025")]
    [TestCase("1.25e20", "125000000000000000000")]
    public void KeepsEveryDigitWhenItExpandsAnExponent(string authored, string written)
    {
        // The runtime writes these as 1.5E-05, 2.5E-07 and 1.25E+20, each with more than one digit. For a float of one
        // digit, a count of zeros that leaves no room for the other digits is still the right count.
        AssertRankRetentionFactorWrittenAs(authored, written);
    }

    /// <summary>
    ///     Asserts that sniper.xml with its Subreasoner action given the authored NothingEligibleCycleLimit is written
    ///     with the expected one, and that the two read as the same integer.
    /// </summary>
    private void AssertSubreasonerLimitWrittenAs(string authored, string expected)
    {
        AuthoringDocument document = Open(SniperWithSubreasoner($"NothingEligibleCycleLimit=\"{authored}\""));

        string written = CanonicalWriter.Write(document, _factories);

        Assert.Multiple(() =>
        {
            Assert.That(written,
                Is.EqualTo(CoreWriterText(SniperWithSubreasoner($"NothingEligibleCycleLimit=\"{expected}\""))));
            AssertReadsAsAuthored(Carrying(document.Root, "Type", "Subreasoner"), written,
                (SpecificationNode node, out int value) => node.ReadInt("NothingEligibleCycleLimit", out value));
        });
    }

    /// <summary>
    ///     Asserts that guard.xml with its ExecutionHistory consideration's RankRetentionFactor authored as given is
    ///     written with the expected factor, and that the two read as the same float.
    /// </summary>
    private void AssertRankRetentionFactorWrittenAs(string authored, string expected)
    {
        AuthoringDocument document =
            Open(GuardWith("RankRetentionFactor=\"0.6\"", $"RankRetentionFactor=\"{authored}\""));

        string written = CanonicalWriter.Write(document, _factories);

        Assert.Multiple(() =>
        {
            Assert.That(written,
                Is.EqualTo(CoreWriterText(GuardWith("RankRetentionFactor=\"0.6\"",
                    $"RankRetentionFactor=\"{expected}\""))));
            AssertReadsAsAuthored(Carrying(document.Root, "Type", "ExecutionHistory"), written,
                (SpecificationNode node, out float value) => node.ReadFloat("RankRetentionFactor", out value));
        });
    }

    /// <summary>
    ///     Asserts that the reader gives the same value for the element in the written text as for the authored element,
    ///     and that both read as their kind.
    /// </summary>
    /// <remarks>
    ///     Every authored text here is laid out as the writer lays it out, one element to a line. The written text
    ///     therefore holds each element on the line the authored text holds it on, and the element is found there by that
    ///     line.
    /// </remarks>
    private void AssertReadsAsAuthored<TValue>(
        SpecificationNode authored,
        string written,
        AttributeReader<TValue> reader)
    {
        int line = authored.LineNumber;
        SpecificationNode rewritten = Nodes(Read(written)).Single(node => node.LineNumber == line);
        bool authoredReads = reader(authored, out TValue authoredValue);
        bool writtenReads = reader(rewritten, out TValue writtenValue);

        Assert.Multiple(() =>
        {
            Assert.That(authoredReads, Is.True, $"the authored value on line {line} reads as its kind");
            Assert.That(writtenReads, Is.True, $"the written value on line {line} reads as its kind");
            Assert.That(writtenValue, Is.EqualTo(authoredValue),
                $"the written value on line {line} reads as the authored value");
        });
    }

    /// <summary>guard.xml with one piece replaced.</summary>
    private static string GuardWith(string original, string replacement)
    {
        return WithOnePieceReplaced(Shipped("guard.xml"), original, replacement);
    }

    /// <summary>sniper.xml with the given attributes added to its Subreasoner action.</summary>
    private static string SniperWithSubreasoner(string attributes)
    {
        return WithOnePieceReplaced(Shipped("sniper.xml"), "Name=\"TakeTheShot\">",
            $"Name=\"TakeTheShot\" {attributes}>");
    }

    /// <summary>A brain whose one option holds a Rectangle region with the given attributes.</summary>
    private static string BrainWithRectangle(string attributes)
    {
        return $"""
                <Brain>
                    <Reasoner Type="DualUtility">
                        <Option Type="ConsiderationAndAction" Name="Hold">
                            <Consideration Type="RegionHolder">
                                <Region Type="Rectangle" {attributes}/>
                            </Consideration>
                        </Option>
                    </Reasoner>
                </Brain>
                """;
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
        {
            if (attribute == "Type")
            {
                return node.TypeSpelling == text;
            }

            return node.TryGetString(attribute, out string read) && read == text;
        });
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

    /// <summary>
    ///     Reads one attribute of an element through one of the node's readers, such as <c>ReadBool</c>. A delegate of
    ///     the spec's own, since a <c>Func</c> cannot take the <c>out</c> parameter a reader hands its value back through.
    /// </summary>
    private delegate bool AttributeReader<TValue>(SpecificationNode node, out TValue value);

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
