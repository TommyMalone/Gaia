#include <doctest.h>

#include <Helpers/AssertRecorder.h>
#include <Helpers/RecordingWeightFunction.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubWeightedConsideration.h>

#include <memory>

namespace Gaia::Core::Tests::Considerations
{
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::RecordingWeightFunction;
    using Helpers::StubWeightedConsideration;

    /// <summary>Covers <see cref="WeightedConsiderationBase" />.</summary>
    class WeightedConsiderationBaseSpec
    {
    public:
        WeightedConsiderationBaseSpec()
        {
            BuildConsideration();
        }

        void BuildConsideration()
        {
            _reportedWeights = WeightValues(3.0f, 0.5f, 2.0f);

            auto weightFunction = std::make_unique<RecordingWeightFunction>();
            weightFunction->SetResult(_reportedWeights);
            _weightFunction = weightFunction.get();

            _consideration = std::make_unique<StubWeightedConsideration>();
            _consideration->SetWeightFunction(std::move(weightFunction));
            _consideration->SetQueryResult(7.0f);
            _bareConsideration = std::make_unique<StubWeightedConsideration>();
        }

    protected:
        WeightValues _reportedWeights;

        // Port: the consideration owns its weight function, and the fixture keeps a pointer to read it.
        RecordingWeightFunction* _weightFunction = nullptr;

        std::unique_ptr<StubWeightedConsideration> _consideration;
        std::unique_ptr<StubWeightedConsideration> _bareConsideration;
    };

    TEST_SUITE("WeightedConsiderationBaseSpec")
    {
        TEST_CASE_FIXTURE(WeightedConsiderationBaseSpec, "ReportsWhatItsWeightFunctionReturned")
        {
            _consideration->Calculate();

            CHECK(_consideration->GetWeights() == _reportedWeights);
        }

        TEST_CASE_FIXTURE(WeightedConsiderationBaseSpec, "HandsItsQueryResultToTheWeightFunction")
        {
            _consideration->Calculate();

            CHECK(_weightFunction->GetLastFloat() == 7.0f);
        }

        TEST_CASE_FIXTURE(WeightedConsiderationBaseSpec, "ReportsNeutralValuesWithNoWeightFunction")
        {
            _bareConsideration->Calculate();

            CHECK(_bareConsideration->GetWeights() == WeightValues::Neutral);

            // A consideration with no weight function has nowhere to send a measurement, so CalculateWeights is never
            // reached.
            CHECK(_bareConsideration->GetCalculateWeightsCount() == 0);
        }

        TEST_CASE_FIXTURE(WeightedConsiderationBaseSpec, "PassesSelectionAlongToItsWeightFunction")
        {
            _consideration->Select();
            _consideration->Deselect();

            CHECK(_weightFunction->GetSelectCount() == 1);
            CHECK(_weightFunction->GetDeselectCount() == 1);
        }

        TEST_CASE_FIXTURE(WeightedConsiderationBaseSpec, "TracksItsOwnSelectionState")
        {
            _consideration->Select();

            CHECK(_consideration->IsSelected() == true);

            _consideration->Deselect();

            CHECK(_consideration->IsSelected() == false);
        }

        TEST_CASE_FIXTURE(WeightedConsiderationBaseSpec, "SelectsAndDeselectsWithNoWeightFunction")
        {
            CHECK_NO_ASSERTS(_bareConsideration->Select());
            CHECK_NO_ASSERTS(_bareConsideration->Deselect());
        }
    }
}
