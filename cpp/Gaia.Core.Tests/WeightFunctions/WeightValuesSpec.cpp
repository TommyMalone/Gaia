#include <doctest.h>

#include <Helpers/SpecSupport.h>
#include <WeightFunctions/WeightValues.h>

namespace Gaia::Core::Tests::WeightFunctions
{
    using namespace Gaia::Core::WeightFunctions;

    /// <summary>
    ///     Covers <see cref="WeightValues" /> as a value, its equality, its printing, its named values and how it
    ///     describes a rank.
    /// </summary>
    /// <remarks>How the three values steer a decision is covered through the consideration and reasoner specs.</remarks>
    class WeightValuesSpec
    {
    public:
        WeightValuesSpec()
        {
            BuildReports();
        }

        void BuildReports()
        {
            _report = WeightValues(3.0f, 2.0f, 1.0f);
            _sameReport = WeightValues(3.0f, 2.0f, 1.0f);
        }

    protected:
        WeightValues _report;
        WeightValues _sameReport;
    };

    TEST_SUITE("WeightValuesSpec")
    {
        TEST_CASE_FIXTURE(WeightValuesSpec, "EqualsAnotherReportOfTheSameThreeValues")
        {
            CHECK((_report == _sameReport) == true);
            CHECK((_report != _sameReport) == false);

            WeightValues higherRank(_report.GetAddend(), _report.GetMultiplier(), 5.0f);

            CHECK((_report == higherRank) == false);
            CHECK((_report != higherRank) == true);
            CHECK(_report.GetRank() == 1.0f);
            CHECK(higherRank.GetRank() == 5.0f);
        }

        TEST_CASE_FIXTURE(WeightValuesSpec, "EqualsOnlyValuesWithTheSameAddendMultiplierAndRank")
        {
            // Each differs from the report in one of the three values alone, so each value has to match for two reports
            // to be equal.
            WeightValues differingInOneValue[] = {
                WeightValues(4.0f, _report.GetMultiplier(), _report.GetRank()),
                WeightValues(_report.GetAddend(), 4.0f, _report.GetRank()),
                WeightValues(_report.GetAddend(), _report.GetMultiplier(), 4.0f),
            };

            for (WeightValues other : differingInOneValue)
            {
                CHECK_MESSAGE(_report.Equals(other) == false, other.ToString());
                CHECK_MESSAGE((_report == other) == false, other.ToString());
            }
        }

        // Skipped: EqualsTheSameReportArrivingBoxed, which covers only Equals(object), and C++ has no common object type
        // to box a value into.

        TEST_CASE_FIXTURE(WeightValuesSpec, "HashesEqualReportsAlike")
        {
            CHECK(_report.GetHashCode() == _sameReport.GetHashCode());
        }

        TEST_CASE_FIXTURE(WeightValuesSpec, "PrintsAllThreeValuesByName")
        {
            CHECK(_report.ToString() == "Addend 3, Multiplier 2, Rank 1");
        }

        TEST_CASE_FIXTURE(WeightValuesSpec, "ContributesNothingAsNeutral")
        {
            CHECK_MESSAGE(WeightValues::Neutral.GetAddend() == 0.0f, "the summing identity");
            CHECK_MESSAGE(WeightValues::Neutral.GetMultiplier() == 1.0f, "the multiplying identity");
            CHECK_MESSAGE(WeightValues::Neutral.GetRank() == (std::numeric_limits<float>::lowest)(),
                          "beneath every configured rank");
        }

        TEST_CASE_FIXTURE(WeightValuesSpec, "GivesNeutralAndVetoedNoRank")
        {
            CHECK_MESSAGE(WeightValues::NoRank == (std::numeric_limits<float>::lowest)(), "beneath every configured rank");
            CHECK(WeightValues::Neutral.GetRank() == WeightValues::NoRank);
            CHECK(WeightValues::Vetoed.GetRank() == WeightValues::NoRank);
        }

        // Skipped: DescribesARankOfNoRankAsHavingNoDefault, which covers only DescribeAttributes, a description for
        // loading from a file.

        TEST_CASE_FIXTURE(WeightValuesSpec, "VetoesOnlyThroughItsMultiplierAsVetoed")
        {
            // Everything but the multiplier stays at the identity, so a veto neither raises nor outranks anything.
            CHECK(WeightValues::Vetoed.GetMultiplier() == 0.0f);
            CHECK(WeightValues::Vetoed.GetAddend() == WeightValues::Neutral.GetAddend());
            CHECK(WeightValues::Vetoed.GetRank() == WeightValues::Neutral.GetRank());
        }

        // Not in the pilot: RankAttributeOver, a helper for the skipped description test.
    }
}
