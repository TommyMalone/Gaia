#include <string_view>

#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Considerations/ConsiderationBase.h>
#include <Considerations/GroupConsideration.h>
#include <Considerations/TuningConsideration.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordAction.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubConsideration.h>
#include <Helpers/StubOption.h>
#include <Options/OptionBase.h>

#include <memory>
#include <string>
#include <vector>

namespace Gaia::Core::Tests::Options
{
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Considerations::GroupConsideration;
    using Gaia::Core::Considerations::TuningConsideration;
    using Gaia::Core::Options::OptionBase;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::GetPointers;
    using Helpers::MakeOwnedList;
    using Helpers::RecordAction;
    using Helpers::StubConsideration;
    using Helpers::StubOption;

    /// <summary>
    ///     Covers how the considerations an option takes learn which option they belong to, and the Considerations and
    ///     Actions lists through which an option reports what it holds, in the order they were added.
    /// </summary>
    /// <remarks>
    ///     The rest of <see cref="OptionBase" /> is covered elsewhere. The Name read in Init, the default tuning
    ///     consideration and the fixed-values warning are covered in ConsiderationAndActionOptionSpec, and combining,
    ///     screening and the lifecycle through the reasoner specs.
    /// </remarks>
    class OptionBaseSpec
    {
    public:
        OptionBaseSpec()
        {
            BuildOption();
        }

        void BuildOption()
        {
            auto consideration = std::make_unique<StubConsideration>(WeightValues::Neutral);
            _consideration = consideration.get();
            _option = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(consideration)),
                                                   MakeOwnedList<ActionBase>());
        }

    protected:
        // Port: the option owns its consideration, and the fixture keeps a pointer to read it.
        StubConsideration* _consideration = nullptr;
        std::unique_ptr<StubOption> _option;

        /// <summary>A consideration that records its own Option at the moment OnAttach runs.</summary>
        class AttachRecordingConsideration final : public ConsiderationBase
        {
        public:
            // Internal to the library.
            /// <summary>The Option this consideration read when OnAttach ran, or null until it has run.</summary>
            OptionBase* GetOptionWhenAttached() const
            {
                return _optionWhenAttached;
            }

        private:
            /// <summary>The Option this consideration read when OnAttach ran, or null until it has run.</summary>
            void SetOptionWhenAttached(OptionBase* value)
            {
                _optionWhenAttached = value;
            }

        public:
            /// <inheritdoc />
            void Calculate() override
            {
                SetWeights(WeightValues::Neutral);
            }

        protected:
            /// <summary>Records Option as it stands when the hook runs.</summary>
            void OnAttach([[maybe_unused]] OptionBase& option) override
            {
                SetOptionWhenAttached(GetOption());
            }

        private:
            // Backing field of the auto-property above.
            OptionBase* _optionWhenAttached = nullptr;

        public:
            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "AttachRecordingConsideration";
            }
        };
    };

    TEST_SUITE("OptionBaseSpec")
    {
        TEST_CASE_FIXTURE(OptionBaseSpec, "TellsAConsiderationWhichOptionItBelongsTo")
        {
            CHECK(_consideration->GetOption() == _option.get());
        }

        TEST_CASE_FIXTURE(OptionBaseSpec, "TellsAConsiderationAddedAfterConstructionWhichOptionItBelongsTo")
        {
            auto lateConsideration = std::make_unique<StubConsideration>(WeightValues::Neutral);
            StubConsideration* late = lateConsideration.get();

            _option->AddConsideration(std::move(lateConsideration));

            CHECK(late->GetOption() == _option.get());
        }

        TEST_CASE_FIXTURE(OptionBaseSpec, "TellsTheConsiderationsInsideAGroupWhichOptionTheyBelongTo")
        {
            // Port: the group owns the inner consideration and the option owns the group, so the test keeps a pointer
            // to each.
            auto ownedInnerConsideration = std::make_unique<StubConsideration>(WeightValues::Neutral);
            StubConsideration* innerConsideration = ownedInnerConsideration.get();
            auto ownedNestedGroup =
                std::make_unique<GroupConsideration>(MakeOwnedList<ConsiderationBase>(std::move(ownedInnerConsideration)));
            GroupConsideration* nestedGroup = ownedNestedGroup.get();

            _option->AddConsideration(std::move(ownedNestedGroup));

            CHECK(nestedGroup->GetOption() == _option.get());
            CHECK(innerConsideration->GetOption() == _option.get());
        }

        TEST_CASE_FIXTURE(OptionBaseSpec, "SetsTheOptionBeforeOnAttachRuns")
        {
            auto recorder = std::make_unique<AttachRecordingConsideration>();
            AttachRecordingConsideration* recording = recorder.get();

            _option->AddConsideration(std::move(recorder));

            CHECK(recording->GetOptionWhenAttached() == _option.get());
        }

        TEST_CASE_FIXTURE(OptionBaseSpec, "LeavesAConsiderationNoOptionUntilOneTakesIt")
        {
            StubConsideration looseConsideration(WeightValues::Neutral);

            CHECK(looseConsideration.GetOption() == nullptr);
        }

        TEST_CASE_FIXTURE(OptionBaseSpec, "ReportsTheConsiderationsThatScoreItInTheOrderTheyWereAdded")
        {
            // A neutral tuning consideration of its own keeps the option from being given the default one, so the set
            // holds exactly what this test added.
            auto neutralTuning = std::make_unique<TuningConsideration>(WeightValues::Neutral);
            auto score = std::make_unique<StubConsideration>(WeightValues::Neutral);
            std::vector<ConsiderationBase*> expected = {score.get(), neutralTuning.get()};
            StubOption option(MakeOwnedList<ConsiderationBase>(std::move(score), std::move(neutralTuning)),
                              MakeOwnedList<ActionBase>());

            CHECK(GetPointers(option.GetConsiderations()) == expected);
        }

        TEST_CASE_FIXTURE(OptionBaseSpec, "ReportsTheActionsItRunsInTheOrderTheyWereAdded")
        {
            std::vector<std::string> executed;
            auto firstAction = std::make_unique<RecordAction>("First", executed, false);
            auto secondAction = std::make_unique<RecordAction>("Second", executed, false);
            std::vector<ActionBase*> expected = {firstAction.get(), secondAction.get()};
            StubOption option(MakeOwnedList<ConsiderationBase>(),
                              MakeOwnedList<ActionBase>(std::move(firstAction), std::move(secondAction)));

            CHECK(GetPointers(option.GetActions()) == expected);
        }
    }
}
