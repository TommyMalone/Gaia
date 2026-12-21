#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include <doctest.h>

#include <Curves/Curve.h>
#include <Curves/CurveKeyframe.h>
#include <Factories/AiCreationData.h>
#include <Factories/ComponentDescription.h>
#include <Factories/FactorySet.h>
#include <Factories/SlotDescription.h>
#include <Helpers/AssertRecorder.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <WeightFunctions/CurveWeightFunction.h>
#include <WeightFunctions/WeightFunctionBase.h>
#include <WeightFunctions/WeightValues.h>

namespace Gaia::Core::Tests::WeightFunctions
{
    using namespace Gaia::Core::WeightFunctions;
    using Gaia::Core::Curves::Curve;
    using Gaia::Core::Curves::CurveKeyframe;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Factories::ComponentDescription;
    using Gaia::Core::Factories::SlotDescription;
    using Helpers::IsWithin;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;

    /// <summary>Covers <see cref="CurveWeightFunction" />.</summary>
    class CurveWeightFunctionSpec
    {
    public:
        CurveWeightFunctionSpec()
        {
            BuildCurves();
        }

        void BuildCurves()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _risingCurve = BuildStraightLine(0.0f, 4.0f);
            _fallingCurve = BuildStraightLine(1.0f, 0.0f);
        }

    protected:
        std::unique_ptr<RecordingLogSink> _logSink;

        static constexpr float Tolerance = 0.0001f;

        // Port: each curve is held here until a test hands it to the function, which owns it from then on.
        std::unique_ptr<Curve> _risingCurve;
        std::unique_ptr<Curve> _fallingCurve;

        /// <summary>Builds a curve running straight from one value to another across inputs of 0 to 10.</summary>
        static std::unique_ptr<Curve> BuildStraightLine(float valueAtZero, float valueAtTen)
        {
            auto curve = std::make_unique<Curve>();

            CurveKeyframe start(0.0f, valueAtZero);
            CurveKeyframe end(10.0f, valueAtTen);

            curve->AddKeyframe(start);
            curve->AddKeyframe(end);

            curve->SetLinearTangents();

            return curve;
        }

        // Port only: Replace, string.Replace, every occurrence of the old text replaced with the new.
        static std::string Replace(std::string_view text, std::string_view oldValue, std::string_view newValue)
        {
            std::string replaced;
            std::size_t start = 0;

            for (std::size_t found = text.find(oldValue); found != std::string_view::npos;
                 found = text.find(oldValue, start))
            {
                replaced.append(text.substr(start, found - start)).append(newValue);
                start = found + oldValue.size();
            }

            replaced.append(text.substr(start));
            return replaced;
        }
    };

    TEST_SUITE("CurveWeightFunctionSpec")
    {
        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "ReportsAnAddendFromItsAddendCurveAndLeavesTheMultiplierAlone")
        {
            CurveWeightFunction weightFunction;
            weightFunction.SetAddendCurve(std::move(_risingCurve));

            WeightValues weights = weightFunction.CalculateFloat(5.0f);

            CHECK(IsWithin(weights.GetAddend(), 2.0f, Tolerance));
            CHECK(weights.GetMultiplier() == 1.0f);
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "ReportsAMultiplierFromItsMultiplierCurveAndContributesNoAddend")
        {
            CurveWeightFunction weightFunction;
            weightFunction.SetMultiplierCurve(std::move(_fallingCurve));

            WeightValues weights = weightFunction.CalculateFloat(5.0f);

            CHECK(weights.GetAddend() == 0.0f);
            CHECK(IsWithin(weights.GetMultiplier(), 0.5f, Tolerance));
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "UsesEachCurveForItsOwnChannel")
        {
            CurveWeightFunction weightFunction;
            weightFunction.SetAddendCurve(std::move(_risingCurve));
            weightFunction.SetMultiplierCurve(std::move(_fallingCurve));

            WeightValues weights = weightFunction.CalculateFloat(5.0f);

            CHECK(IsWithin(weights.GetAddend(), 2.0f, Tolerance));
            CHECK(IsWithin(weights.GetMultiplier(), 0.5f, Tolerance));
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "ClampsAMultiplierCurveAtTheVeto")
        {
            std::unique_ptr<Curve> divingCurve = BuildStraightLine(1.0f, -1.0f);

            CurveWeightFunction weightFunction;
            weightFunction.SetMultiplierCurve(std::move(divingCurve));

            CHECK(IsWithin(weightFunction.CalculateFloat(0.0f).GetMultiplier(), 1.0f, Tolerance));
            CHECK_MESSAGE(weightFunction.CalculateFloat(10.0f).GetMultiplier() == 0.0f,
                          "below 0 clamps to the veto rather than flipping the weight");
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "ReportsNeutralValuesWithNoCurves")
        {
            CurveWeightFunction weightFunction;

            CHECK(weightFunction.CalculateFloat(5.0f) == WeightValues::Neutral);
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "ReportsTheSameRankWhateverTheInput")
        {
            // Rank names a tier rather than a quantity, so it is configured rather than curved.
            CurveWeightFunction weightFunction;
            weightFunction.SetAddendCurve(std::move(_risingCurve));
            weightFunction.SetRank(2.0f);

            CHECK(weightFunction.CalculateFloat(0.0f).GetRank() == 2.0f);
            CHECK(weightFunction.CalculateFloat(5.0f).GetRank() == 2.0f);
            CHECK(weightFunction.CalculateFloat(10.0f).GetRank() == 2.0f);
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "ConvertsAnIntAsAFloat")
        {
            CurveWeightFunction weightFunction;
            weightFunction.SetAddendCurve(std::move(_risingCurve));

            CHECK(IsWithin(weightFunction.CalculateInt(5).GetAddend(), 2.0f, Tolerance));
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "RefusesInputTypesItHasNoConversionFor")
        {
            CurveWeightFunction weightFunction;
            weightFunction.SetAddendCurve(std::move(_risingCurve));

            CHECK_ASSERTS(weightFunction.CalculateBool(true));
            CHECK_ASSERTS(weightFunction.CalculateString("Enemy"));
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "LoadsItsCurvesAndRank")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"Curve\" Rank=\"5\">\n"
                                                 "    <AddendCurve>\n"
                                                 "        <Keyframe Input=\"0\" Value=\"0\"/>\n"
                                                 "        <Keyframe Input=\"10\" Value=\"4\"/>\n"
                                                 "    </AddendCurve>\n"
                                                 "    <MultiplierCurve>\n"
                                                 "        <Keyframe Input=\"0\" Value=\"1\"/>\n"
                                                 "    </MultiplierCurve>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            CurveWeightFunction loaded;

            CHECK(loaded.Init(creationData) == true);

            WeightValues atTheTop = loaded.CalculateFloat(10.0f);

            CHECK(IsWithin(atTheTop.GetAddend(), 4.0f, Tolerance));
            CHECK(IsWithin(atTheTop.GetMultiplier(), 1.0f, Tolerance));
            CHECK(atTheTop.GetRank() == 5.0f);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "LoadsEveryAttributeItsDescriptionNames")
        {
            // The snippet spells every name as the description spells it, so it loads only if OnInit reads by the same
            // names the description holds, at the positions it holds them.
            const ComponentDescription& description = CurveWeightFunction::Description();
            std::string rank = description.GetAttributes()[0].GetSpelling();
            const SlotDescription& addendCurve = description.GetSlots()[0];
            const SlotDescription& multiplierCurve = description.GetSlots()[1];
            std::string linear = addendCurve.GetInline()->GetAttributes()[0].GetSpelling();
            const SlotDescription& keyframe = addendCurve.GetInline()->GetSlots()[0];
            std::string input = keyframe.GetInline()->GetAttributes()[0].GetSpelling();
            std::string value = keyframe.GetInline()->GetAttributes()[1].GetSpelling();
            std::string inTangent = keyframe.GetInline()->GetAttributes()[2].GetSpelling();
            std::string outTangent = keyframe.GetInline()->GetAttributes()[3].GetSpelling();

            std::string snippet =
                "<WeightFunction Type=\"Curve\" " + rank + "=\"5\">\n" +
                "    <" + addendCurve.GetSpelling() + ">\n" +
                "        <" + keyframe.GetSpelling() + " " + input + "=\"0\" " + value + "=\"0\" " + outTangent + "=\"1\"/>\n" +
                "        <" + keyframe.GetSpelling() + " " + input + "=\"10\" " + value + "=\"4\" " + inTangent + "=\"2\"/>\n" +
                "    </" + addendCurve.GetSpelling() + ">\n" +
                "    <" + multiplierCurve.GetSpelling() + " " + linear + "=\"true\">\n" +
                "        <" + keyframe.GetSpelling() + " " + input + "=\"0\" " + value + "=\"1\"/>\n" +
                "        <" + keyframe.GetSpelling() + " " + input + "=\"10\" " + value + "=\"0\"/>\n" +
                "    </" + multiplierCurve.GetSpelling() + ">\n" +
                "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            CurveWeightFunction loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(_logSink->GetEntries().empty());
            CHECK(loaded.GetRank() == 5.0f);
            CHECK((loaded.GetAddendCurve() != nullptr && !loaded.GetAddendCurve()->GetKeyframes().empty() &&
                   loaded.GetAddendCurve()->GetKeyframes()[0].GetOutTangent() == 1.0f));
            CHECK((loaded.GetAddendCurve() != nullptr && loaded.GetAddendCurve()->GetKeyframes().size() > 1 &&
                   loaded.GetAddendCurve()->GetKeyframes()[1].GetInTangent() == 2.0f));
            CHECK_MESSAGE(IsWithin(loaded.CalculateFloat(5.0f).GetMultiplier(), 0.5f, Tolerance),
                          "the multiplier curve is straight, so it passes through the midpoint");
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "StraightensACurveMarkedLinear")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"Curve\">\n"
                                                 "    <AddendCurve Linear=\"true\">\n"
                                                 "        <Keyframe Input=\"0\" Value=\"0\"/>\n"
                                                 "        <Keyframe Input=\"10\" Value=\"4\"/>\n"
                                                 "    </AddendCurve>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            CurveWeightFunction loaded;

            CHECK(loaded.Init(creationData) == true);

            // A Keyframe element loaded without InTangent or OutTangent carries tangents of 0, and without Linear the
            // ease they give would pass through 0.625 here. The straight line passes through 1 exactly.
            CHECK(IsWithin(loaded.CalculateFloat(2.5f).GetAddend(), 1.0f, Tolerance));
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "WarnsAboutAMultiplierCurveAuthoredBelowZero")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"Curve\">\n"
                                                 "    <MultiplierCurve>\n"
                                                 "        <Keyframe Input=\"0\" Value=\"1\"/>\n"
                                                 "        <Keyframe Input=\"10\" Value=\"-1\"/>\n"
                                                 "    </MultiplierCurve>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            CurveWeightFunction loaded;

            CHECK_MESSAGE(loaded.Init(creationData) == true, "a diving curve loads, clamped rather than refused");
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Warning guard.xml Line 2, the MultiplierCurve element dips below 0 and will be clamped to 0",
                  });
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "RefusesACurveThatRepeatsAnInput")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"Curve\">\n"
                                                 "    <AddendCurve>\n"
                                                 "        <Keyframe Input=\"0\" Value=\"0\"/>\n"
                                                 "        <Keyframe Input=\"5\" Value=\"2\"/>\n"
                                                 "        <Keyframe Input=\"5\" Value=\"4\"/>\n"
                                                 "    </AddendCurve>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            CurveWeightFunction loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 5, the Keyframe element repeats the input 5 of the Keyframe on line 4",
                  });
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "RefusesAnAttributeOnAKeyframe")
        {
            // A keyframe is an inline element inside an inline curve element, two levels below the function, and the
            // check enters both with their own descriptions.
            constexpr std::string_view snippet = "<WeightFunction Type=\"Curve\">\n"
                                                 "    <AddendCurve>\n"
                                                 "        <Keyframe Input=\"0\" Value=\"0\" Ranck=\"1\"/>\n"
                                                 "    </AddendCurve>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            // Port only: the local the C# declares inside the call as out WeightFunctionBase? loaded.
            std::unique_ptr<WeightFunctionBase> loaded;
            bool wasCreated = creationData.GetFactories().GetWeightFunctions().TryCreate(creationData, loaded);

            CHECK(wasCreated == false);
            CHECK(loaded == nullptr);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 3, the Keyframe element does not take the Ranck attribute",
                  });
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "RefusesACurveElementWithNoKeyframes")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"Curve\">\n"
                                                 "    <AddendCurve/>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            // The factory refuses the short slot inside the inline curve element after Init returns true, so the test loads
            // through the factory rather than calling Init.
            // Port only: the local the C# declares inside the call as out WeightFunctionBase? loaded.
            std::unique_ptr<WeightFunctionBase> loaded;
            bool wasCreated = creationData.GetFactories().GetWeightFunctions().TryCreate(creationData, loaded);

            CHECK(wasCreated == false);
            CHECK(loaded == nullptr);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 2, the AddendCurve element has no Keyframe element",
                  });
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "RefusesEachMalformedPieceOfACurve")
        {
            // Port: the eight [TestCase] rows, each run in turn as piece, malformedPiece and refusal.
            struct Row
            {
                std::string_view piece;
                std::string_view malformedPiece;
                std::string_view refusal;
            };
            const Row rows[] = {
                {"Rank=\"5\"", "Rank=\"high\"",
                 "Line 1, the WeightFunction element's Rank is not a number, it reads \"high\""},
                {"<MultiplierCurve>", "<MultiplierCurve Linear=\"sometimes\">",
                 "Line 6, the MultiplierCurve element's Linear is not true or false, it reads \"sometimes\""},
                {"<Keyframe Input=\"10\"", "<Point Input=\"10\"",
                 "Line 4, the AddendCurve element does not take Point elements"},
                {"Input=\"0\" Value=\"0\"", "Input=\"low\" Value=\"0\"",
                 "Line 3, the Keyframe element's Input is not a number, it reads \"low\""},
                {"Value=\"4\"", "Value=\"high\"",
                 "Line 4, the Keyframe element's Value is not a number, it reads \"high\""},
                {"InTangent=\"0\"", "InTangent=\"steep\"",
                 "Line 3, the Keyframe element's InTangent is not a number, it reads \"steep\""},
                {"OutTangent=\"1\"", "OutTangent=\"steep\"",
                 "Line 3, the Keyframe element's OutTangent is not a number, it reads \"steep\""},
                {"Linear=\"false\"", "Linear=\"sometimes\"",
                 "Line 2, the AddendCurve element's Linear is not true or false, it reads \"sometimes\""},
            };

            for (const Row& row : rows)
            {
                std::string_view piece = row.piece;
                std::string_view malformedPiece = row.malformedPiece;
                std::string_view refusal = row.refusal;
                CAPTURE(piece);

                // Port: NUnit runs the fixture's SetUp afresh for each row, so each row starts with a sink of its own.
                BuildCurves();

                // A function that loads as written, each case making one of its pieces malformed. The keyframe and Linear
                // pieces sit in the AddendCurve, which the function keeps as loaded, so a malformed piece let through there
                // shows as a function that loads. A MultiplierCurve is read again for negative keyframes, and a malformed piece
                // let through there leaves that read a null curve to read through instead.
                constexpr std::string_view wellFormed = "<WeightFunction Type=\"Curve\" Rank=\"5\">\n"
                                                        "    <AddendCurve Linear=\"false\">\n"
                                                        "        <Keyframe Input=\"0\" Value=\"0\" InTangent=\"0\" OutTangent=\"1\"/>\n"
                                                        "        <Keyframe Input=\"10\" Value=\"4\"/>\n"
                                                        "    </AddendCurve>\n"
                                                        "    <MultiplierCurve>\n"
                                                        "        <Keyframe Input=\"0\" Value=\"1\"/>\n"
                                                        "    </MultiplierCurve>\n"
                                                        "</WeightFunction>";
                // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points
                // at.
                LoadingSpecHelpers::LoadedSnippet parsed =
                    LoadingSpecHelpers::ParseForLoad(Replace(wellFormed, piece, malformedPiece), *_logSink);
                AiCreationData& creationData = parsed.CreationData;

                // The factory refuses a stray child before Init runs, so each case loads through the factory.
                // Port only: the local the C# declares inside the call as out WeightFunctionBase? loaded.
                std::unique_ptr<WeightFunctionBase> loaded;
                bool wasCreated = creationData.GetFactories().GetWeightFunctions().TryCreate(creationData, loaded);

                CHECK(wasCreated == false);
                CHECK(loaded == nullptr);
                CHECK(_logSink->GetEntries().at(0) == "Error guard.xml " + std::string(refusal));
            }
        }
    }
}
