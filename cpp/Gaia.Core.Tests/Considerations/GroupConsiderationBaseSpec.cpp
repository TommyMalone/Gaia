#include <string_view>

#include <doctest.h>

#include <Considerations/ConsiderationBase.h>
#include <Considerations/GroupConsiderationBase.h>
#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordingGroupConsideration.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubConsideration.h>
#include <WeightFunctions/WeightValues.h>

#include <memory>

namespace Gaia::Core::Tests::Considerations
{
    using namespace Gaia::Core::Considerations;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::LoadingSpecHelpers;
    using Helpers::MakeOwnedList;
    using Helpers::RecordingGroupConsideration;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;
    using Helpers::StubConsideration;

    /// <summary>
    ///     Covers the order in which <see cref="GroupConsiderationBase" /> calculates, combines and loads for a group
    ///     deriving it, and what it reports and hands the group's rule.
    /// </summary>
    /// <remarks>
    ///     The group is a <see cref="RecordingGroupConsideration" />, which records what it saw when the base asked it.
    ///     That the shipped group, rebuilt on the base, combines, selects and loads as before is covered in
    ///     <see cref="GroupConsiderationSpec" />.
    /// </remarks>
    class GroupConsiderationBaseSpec
    {
    public:
        GroupConsiderationBaseSpec()
        {
            BuildSink();
        }

        void BuildSink()
        {
            _logSink = std::make_unique<RecordingLogSink>();
        }

    protected:
        static constexpr WeightValues FirstReport = WeightValues(2.0f, 0.5f, 1.0f);
        static constexpr WeightValues SecondReport = WeightValues(3.0f, 0.5f, 4.0f);

        std::unique_ptr<RecordingLogSink> _logSink;

        /// <summary>A consideration whose Calculate adds 1 to its addend, so a reader can tell whether it has calculated.</summary>
        class CountingConsideration final : public ConsiderationBase
        {
        public:
            /// <summary>Adds 1 to the addend.</summary>
            void Calculate() override
            {
                SetWeights(WeightValues(GetWeights().GetAddend() + 1.0f, GetWeights().GetMultiplier(),
                                        GetWeights().GetRank()));
            }

        public:
            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "CountingConsideration";
            }
        };
    };

    TEST_SUITE("GroupConsiderationBaseSpec")
    {
        TEST_CASE_FIXTURE(GroupConsiderationBaseSpec, "CalculatesWhatItHoldsBeforeAskingHowToCombine")
        {
            // Port: the group owns what it holds, and the test keeps a pointer to read it.
            auto ownedCounting = std::make_unique<CountingConsideration>();
            CountingConsideration* counting = ownedCounting.get();
            RecordingGroupConsideration group(MakeOwnedList<ConsiderationBase>(std::move(ownedCounting)));

            group.Calculate();

            CHECK_MESSAGE(counting->GetWeights().GetAddend() == 1.0f, "the held consideration calculated once");
            CHECK_MESSAGE(group.GetFirstAddendAtCombine() == 1.0f,
                          "the held consideration had calculated when the group was asked how to combine");
        }

        TEST_CASE_FIXTURE(GroupConsiderationBaseSpec, "ReportsWhatCombineWeightsAnswers")
        {
            WeightValues answer(7.0f, 0.5f, 2.0f);
            auto first = std::make_unique<StubConsideration>(FirstReport);
            auto second = std::make_unique<StubConsideration>(SecondReport);
            RecordingGroupConsideration group(MakeOwnedList<ConsiderationBase>(std::move(first), std::move(second)));
            group.SetAnswer(answer);

            group.Calculate();

            CHECK(group.GetWeights() == answer);
        }

        TEST_CASE_FIXTURE(GroupConsiderationBaseSpec, "HandsARuleTheStandardTotals")
        {
            // The addends are summed, the multipliers multiplied, and the highest rank taken.
            WeightValues standardTotals(5.0f, 0.25f, 4.0f);
            auto first = std::make_unique<StubConsideration>(FirstReport);
            auto second = std::make_unique<StubConsideration>(SecondReport);
            RecordingGroupConsideration group(MakeOwnedList<ConsiderationBase>(std::move(first), std::move(second)));

            group.Calculate();

            CHECK(group.GetTotalsAtCombine() == standardTotals);
        }

        TEST_CASE_FIXTURE(GroupConsiderationBaseSpec, "LoadsWhatItHoldsBeforeItsOwnConfiguration")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"RecordingGroup\">\n"
                                                 "    <Consideration Type=\"Tuning\" Addend=\"1\"/>\n"
                                                 "    <Consideration Type=\"Tuning\" Addend=\"2\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            RecordingGroupConsideration loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK_MESSAGE(loaded.GetCountAtGroupInit() == 2, "both held considerations were in when the hook ran");
        }

        TEST_CASE_FIXTURE(GroupConsiderationBaseSpec, "RefusesWhenItsOwnConfigurationFails")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"RecordingGroup\">\n"
                                                 "    <Consideration Type=\"Tuning\" Addend=\"1\"/>\n"
                                                 "    <Consideration Type=\"Tuning\" Addend=\"2\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            RecordingGroupConsideration loaded;
            loaded.SetGroupInitAnswer(false);

            CHECK(loaded.Init(creationData) == false);
            CHECK_MESSAGE(loaded.GetCountAtGroupInit() == 2, "both held considerations loaded before the hook refused");
        }

        TEST_CASE_FIXTURE(GroupConsiderationBaseSpec, "SkipsItsOwnConfigurationWhenAHeldConsiderationFailsToLoad")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"RecordingGroup\">\n"
                                                 "    <Consideration Type=\"Unregistered\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            RecordingGroupConsideration loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 2, the Consideration element's type Unregistered is not registered",
                  });
            CHECK_MESSAGE(loaded.GetCountAtGroupInit() == -1, "the hook never ran");
        }
    }
}
