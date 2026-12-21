#include "Considerations/VariableConsiderationBase.h"

#include <string>

#include "Services/Log/LogSinkExtensions.h"

namespace Gaia::Core::Considerations
{
    using DataStores::DataStoreBase;
    using Strings::AiString;
    using WeightFunctions::WeightFunctionBase;
    using WeightFunctions::WeightValues;

    Services::Log::TraceLogSink VariableConsiderationBase::DefaultLogSink;

    DataStoreBase* VariableConsiderationBase::GetDataStore() const
    {
        return _dataStore;
    }

    void VariableConsiderationBase::SetDataStore(DataStoreBase* value)
    {
        _dataStore = value;
    }

    AiString VariableConsiderationBase::GetVariableName() const
    {
        return _variableName;
    }

    void VariableConsiderationBase::SetVariableName(AiString value)
    {
        _variableName = value;
    }

    WeightValues VariableConsiderationBase::GetMissingVariableWeights() const
    {
        return _missingVariableWeights;
    }

    void VariableConsiderationBase::SetMissingVariableWeights(WeightValues value)
    {
        _missingVariableWeights = value;
    }

    Services::Log::ILogSink& VariableConsiderationBase::GetLogSink() const
    {
        return *_logSink;
    }

    void VariableConsiderationBase::SetLogSink(Services::Log::ILogSink& value)
    {
        _logSink = &value;
    }

    AiString VariableConsiderationBase::GetLogChannel() const
    {
        return _logChannel;
    }

    void VariableConsiderationBase::SetLogChannel(AiString value)
    {
        _logChannel = value;
    }

    WeightValues VariableConsiderationBase::CalculateWeights(WeightFunctionBase& weightFunction)
    {
        if (GetDataStore() == nullptr)
        {
            return GetMissingVariableWeightsOrWarn();
        }

        return CalculateWeights(weightFunction, *GetDataStore());
    }

    WeightValues VariableConsiderationBase::GetMissingVariableWeightsOrWarn(std::optional<std::string_view> readKind)
    {
        if (!_missingConfigured && !_missingVariableReported)
        {
            _missingVariableReported = true;

            Services::Log::LogWarning(GetLogSink(), GetLogChannel(),
                                      "the " + GetVariableName().GetText() + " variable has never been written as " +
                                          std::string(readKind.value_or(GetQueryPhrase())) +
                                          ", returning the default missing variable weight values");
        }

        return GetMissingVariableWeights();
    }
}
