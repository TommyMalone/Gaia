#include "Considerations/VariableConsiderationBase.h"

#include <memory>
#include <string>

#include "Factories/AiCreationData.h"
#include "Factories/AttributeKind.h"
#include "Factories/ConceptualAbstraction.h"
#include "Factories/DescriptionBuilder.h"
#include "Services/Log/LogSinkExtensions.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Considerations
{
    using DataStores::DataStoreBase;
    using DataStores::DataStoreValueType;
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Factories::SlotDescription;
    using Specifications::SpecificationNode;
    using Strings::AiString;
    using WeightFunctions::WeightFunctionBase;
    using WeightFunctions::WeightValues;

    struct VariableConsiderationBase::StaticFields
    {
        SlotDescription MissingSlot = SlotDescription("Missing", "Missing", WeightValues::Description(), 0, 1);

        AttributeDescription VariableAttribute = AttributeDescription::Required(
            "Variable", "Variable", AttributeKind::String, "The name of the value to read.");
    };

    const VariableConsiderationBase::StaticFields& VariableConsiderationBase::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const SlotDescription& VariableConsiderationBase::MissingSlot()
    {
        return GetStaticFields().MissingSlot;
    }

    const AttributeDescription& VariableConsiderationBase::VariableAttribute()
    {
        return GetStaticFields().VariableAttribute;
    }

    constinit Services::Log::TraceLogSink VariableConsiderationBase::DefaultLogSink;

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

    bool VariableConsiderationBase::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        // Port only: the local the C# declares inside the call as out string variableName.
        std::string variableName;

        if (!node.ReadString(VariableAttribute().GetName(), variableName))
        {
            return false;
        }

        SetVariableName(variableName);
        SetLogSink(creationData.GetLogSink());
        SetLogChannel(creationData.GetLogChannel());

        if (!TryReadStore(node, creationData))
        {
            return false;
        }

        // Every child is a Missing or a WeightFunction, since the factory refused anything else against the
        // description, and the factory refuses an element with no WeightFunction once this returns.
        for (const std::shared_ptr<SpecificationNode>& child : node.GetChildren())
        {
            if (child->GetName() == MissingSlot().GetName())
            {
                // Port only: the local the C# declares inside the call as out WeightValues missingWeights.
                WeightValues missingWeights;

                if (!WeightValues::TryRead(*child, missingWeights))
                {
                    return false;
                }

                SetMissingVariableWeights(missingWeights);
                _missingConfigured = true;
            }
            else if (child->GetName() == WeightFunctionSlot().GetName())
            {
                if (!TryLoadWeightFunction(*child, creationData))
                {
                    return false;
                }
            }
        }

        return true;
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

    ComponentDescription VariableConsiderationBase::Describe(std::string_view summary, DataStoreValueType variableKind)
    {
        DescriptionBuilder builder(ConceptualAbstraction::Considerations, summary);

        builder.VariableName(VariableAttribute().GetSpelling(), variableKind, VariableAttribute().GetSummary());
        builder.Add(AiCreationData::StoreAttribute());
        builder.Add(MissingSlot());
        builder.Add(WeightFunctionSlot());

        return builder.Build();
    }

    bool VariableConsiderationBase::TryReadStore(SpecificationNode& node, const AiCreationData& creationData)
    {
        // Port only: the local the C# declares inside the call as out DataStoreBase? store.
        DataStoreBase* store = nullptr;

        if (!creationData.TryReadStore(node, store))
        {
            return false;
        }

        SetDataStore(store);
        return true;
    }
}
