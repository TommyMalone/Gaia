#pragma once

#include <optional>
#include <string_view>

#include "Considerations/WeightedConsiderationBase.h"
#include "DataStores/DataStoreBase.h"
#include "DataStores/DataStoreValueType.h"
#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"
#include "Factories/SlotDescription.h"
#include "Services/Log/ILogSink.h"
#include "Services/Log/TraceLogSink.h"
#include "Strings/AiString.h"
#include "WeightFunctions/WeightFunctionBase.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::Considerations
{
    /// <summary>A consideration that reads a named value out of a data store and hands it to a weight function.</summary>
    /// <remarks>
    ///     The store, the name and the weight function are all configured, so the game writes what it knows onto a
    ///     blackboard and the AI reads it back without either side knowing about the other.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.6.2.3, Listing 8.9</seealso>
    class VariableConsiderationBase : public WeightedConsiderationBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        /// <summary>Describes the optional Missing child OnInit reads by, one set of weight values.</summary>
        static const Factories::SlotDescription& MissingSlot();

        /// <summary>Describes the Variable attribute OnInit reads by, which it reads as the text of a name.</summary>
        /// <remarks>
        ///     Each derived consideration reads the value that name stands for as a kind of its own, so
        ///     <see cref="Describe" /> restates the attribute with that kind and takes the spelling and the summary from here.
        /// </remarks>
        static const Factories::AttributeDescription& VariableAttribute();

        bool _missingConfigured = false;

        bool _missingVariableReported = false;

        // Port only: the sink LogSink starts at, which the C# makes with new for each consideration. A TraceLogSink
        // holds no state, so one serves them all.
        static Services::Log::TraceLogSink DefaultLogSink;

    public:
        /// <summary>
        ///     The store to read from. The brain's or the world's blackboard, which the loaded Store attribute names. The
        ///     chapter's Listing 8.9 also reads a target's store, which Gaia does not.
        /// </summary>
        /// <remarks>
        ///     Settable by a derived type as well as by loading, like <see cref="VariableName" />,
        ///     <see cref="MissingVariableWeights" />, <see cref="LogSink" /> and <see cref="LogChannel" />, so a game's own
        ///     variable consideration built outside the library can point at a store of the game's choosing.
        /// </remarks>
        DataStores::DataStoreBase* GetDataStore() const;

        // Internal to the library, and protected to a game's derived class.
        /// <summary>
        ///     The store to read from. The brain's or the world's blackboard, which the loaded Store attribute names. The
        ///     chapter's Listing 8.9 also reads a target's store, which Gaia does not.
        /// </summary>
        /// <remarks>Port: the game owns the store, and keeps it alive for as long as the consideration reads it.</remarks>
        void SetDataStore(DataStores::DataStoreBase* value);

        /// <summary>The name to read.</summary>
        Strings::AiString GetVariableName() const;

        // Internal to the library, and protected to a game's derived class.
        /// <summary>The name to read.</summary>
        void SetVariableName(Strings::AiString value);

        /// <summary>What to report when DataStore is null, or it has nothing under VariableName.</summary>
        /// <remarks>
        ///     Neutral by default, so a variable that has not been written yet leaves its option alone. A configuration that
        ///     would rather veto the option until the value arrives writes Veto="true" on its Missing element, which reads as
        ///     <see cref="WeightValues.Vetoed" />.
        /// </remarks>
        WeightFunctions::WeightValues GetMissingVariableWeights() const;

        // Internal to the library, and protected to a game's derived class.
        /// <summary>What to report when DataStore is null, or it has nothing under VariableName.</summary>
        void SetMissingVariableWeights(WeightFunctions::WeightValues value);

        /// <summary>Where the never-written warning goes. Loading pulls this from the creation data.</summary>
        Services::Log::ILogSink& GetLogSink() const;

        // Internal to the library, and protected to a game's derived class.
        /// <summary>Where the never-written warning goes. Loading pulls this from the creation data.</summary>
        /// <remarks>Port: the game owns the sink, and keeps it alive for as long as the consideration may warn.</remarks>
        void SetLogSink(Services::Log::ILogSink& value);

        /// <summary>What the never-written warning is filed under, usually the character the option belongs to.</summary>
        Strings::AiString GetLogChannel() const;

        // Internal to the library, and protected to a game's derived class.
        /// <summary>What the never-written warning is filed under, usually the character the option belongs to.</summary>
        void SetLogChannel(Strings::AiString value);

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

        /// <inheritdoc />
        WeightFunctions::WeightValues CalculateWeights(WeightFunctions::WeightFunctionBase& weightFunction) override;

        /// <summary>
        ///     Returns <see cref="MissingVariableWeights" />, warning the first time they are served unless a Missing element
        ///     configured them.
        /// </summary>
        /// <remarks>
        ///     <para>
        ///         A typo in a variable name is unreachable by the loader, since names are runtime data, and without this
        ///         warning it reads as a tuning problem. An authored Missing element suppresses the warning, since serving its
        ///         values is then the designed expectation rather than a surprise.
        ///     </para>
        ///     <para>
        ///         A name written as another kind also reads as unwritten through the typed accessor. The store reports the
        ///         mismatch, and this warning follows it with what the consideration served instead.
        ///     </para>
        /// </remarks>
        /// <param name="readKind">
        ///     What the read asked the store for, when that differs from <see cref="QueryPhrase" />, such as an
        ///     entity list read to answer a bool. Null names the query phrase.
        /// </param>
        // Port: named GetMissingVariableWeightsOrWarn, since the property MissingVariableWeights already takes the name
        // GetMissingVariableWeights in C++.
        WeightFunctions::WeightValues GetMissingVariableWeightsOrWarn(
            std::optional<std::string_view> readKind = std::nullopt);

        /// <summary>Reads VariableName from the store and converts it, or reports MissingVariableWeights if it is not there.</summary>
        /// <param name="weightFunction">The configured weight function, never null.</param>
        /// <param name="dataStore">The configured store, never null.</param>
        /// <returns>The weight values this consideration reports this cycle.</returns>
        virtual WeightFunctions::WeightValues CalculateWeights(WeightFunctions::WeightFunctionBase& weightFunction,
                                                               DataStores::DataStoreBase& dataStore) = 0;

    public:
        // Internal to the library.
        /// <summary>
        ///     Builds the description of a variable consideration that reads its variable as the given kind. Every variable
        ///     consideration's description holds the Variable attribute naming the variable, the Store attribute, and the Missing
        ///     and WeightFunction children.
        /// </summary>
        static Factories::ComponentDescription Describe(std::string_view summary,
                                                        DataStores::DataStoreValueType variableKind);

    private:
        /// <summary>Reads the optional Store attribute through the creation data, which owns the blackboards.</summary>
        bool TryReadStore(Specifications::SpecificationNode& node, const Factories::AiCreationData& creationData);

        // Backing fields of the auto-properties above.
        DataStores::DataStoreBase* _dataStore = nullptr;
        Strings::AiString _variableName = Strings::AiString::Empty;
        WeightFunctions::WeightValues _missingVariableWeights = WeightFunctions::WeightValues::Neutral;
        Services::Log::ILogSink* _logSink = &DefaultLogSink;
        Strings::AiString _logChannel = Strings::AiString::Empty;
    };
}
