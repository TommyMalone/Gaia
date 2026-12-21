#include <doctest.h>

#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Helpers/AssertRecorder.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Strings/AiString.h>
#include <WeightFunctions/WeightFunctionBase.h>

#include <memory>
#include <string>

namespace Gaia::Core::Tests::WeightFunctions
{
    using namespace Gaia::Core::WeightFunctions;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Factories::FactorySet;
    using Gaia::Core::Strings::AiString;
    using Helpers::AssertRecorder;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;

    /// <summary>Covers the conversion flags of every weight function a <see cref="FactorySet" /> registers.</summary>
    /// <remarks>
    ///     Loading refuses a weight function under a consideration whose measurement its flags say it cannot convert. So
    ///     a flag that disagrees with its Calculate either refuses a pairing that works or loads one that asserts on the
    ///     decision path. Each function is loaded from an element that writes its Type alone.
    /// </remarks>
    class WeightFunctionConversionSpec
    {
    protected:
        /// <summary>Reports whether the calculation returns rather than failing the "cannot convert" assert.</summary>
        // Port: the calculation is a template parameter, called at once, where the C# takes an Action.
        template <typename TCalculate>
        static bool Converts(TCalculate calculate)
        {
            // Port: the C# runs the calculation inside a try and returns false from the catch of a
            // NotSupportedException. The C++ counts the asserts the calculation fails instead, and checks that the one it
            // counts is the "cannot convert" assert, since any other exception gets past the C# catch and fails the test.
            int assertsBefore = AssertRecorder::GetCount();
            calculate();

            if (AssertRecorder::GetCount() == assertsBefore)
            {
                return true;
            }

            CHECK_MESSAGE((AssertRecorder::GetCount() == assertsBefore + 1 &&
                           AssertRecorder::GetLastMessage().find(" cannot convert a ") != std::string::npos),
                          AssertRecorder::GetLastMessage());

            return false;
        }
    };

    TEST_SUITE("WeightFunctionConversionSpec")
    {
        TEST_CASE_FIXTURE(WeightFunctionConversionSpec, "SetsEachConvertsFlagExactlyWhenItsCalculateConverts")
        {
            // Port only: the set the C# makes with new to read its Types, held here for the walk.
            FactorySet factories;

            for (AiString type : factories.GetWeightFunctions().GetTypes())
            {
                // Port: the sink the C# makes with new inside the call is a named local, since ParseForLoad takes it
                // by reference, and the creation data lives in the parsed snippet, beside the node and the factory set
                // it points at.
                RecordingLogSink logSink;
                LoadingSpecHelpers::LoadedSnippet parsed =
                    LoadingSpecHelpers::ParseForLoad("<WeightFunction Type=\"" + type.GetText() + "\"/>", logSink);
                AiCreationData& creationData = parsed.CreationData;

                // Port only: the local the C# declares inside the call as out WeightFunctionBase? function.
                std::unique_ptr<WeightFunctionBase> function;

                CHECK_MESSAGE(creationData.GetFactories().GetWeightFunctions().TryCreate(creationData, function) == true,
                              type.GetText());
                CHECK_MESSAGE((function != nullptr &&
                               function->ConvertsBool() == Converts([&function]() { function->CalculateBool(true); })),
                              (type.GetText() + " ConvertsBool"));
                CHECK_MESSAGE((function != nullptr &&
                               function->ConvertsInt() == Converts([&function]() { function->CalculateInt(1); })),
                              (type.GetText() + " ConvertsInt"));
                CHECK_MESSAGE((function != nullptr &&
                               function->ConvertsFloat() == Converts([&function]() { function->CalculateFloat(1.0f); })),
                              (type.GetText() + " ConvertsFloat"));
                CHECK_MESSAGE((function != nullptr &&
                               function->ConvertsString() == Converts([&function]() { function->CalculateString("Text"); })),
                              (type.GetText() + " ConvertsString"));
            }
        }
    }
}
