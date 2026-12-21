#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "DataStores/DataStoreEntryEnumerator.h"
#include "DataStores/DataStoreValueType.h"
#include "Services/Log/ILogSink.h"
#include "Services/Log/TraceLogSink.h"
#include "Spatial/Rotation.h"
#include "Spatial/Vector3.h"
#include "Strings/AiString.h"

namespace Gaia::Core::Entities
{
    class EntityBase;
}

namespace Gaia::Core::DataStores
{
    /// <summary>A set of named values that components can write to and read from.</summary>
    /// <remarks>
    ///     <para>
    ///         Data stores are the basis for the blackboards and for the entities, so a component can share information
    ///         without the rest of the AI knowing what is stored or what type it is.
    ///     </para>
    ///     <para>
    ///         Each kind of value has a table of its own rather than one table of type-erased values. A table that holds its
    ///         own kind writes a float or an int without boxing it and reads one as a copy rather than a cast.
    ///     </para>
    ///     <para>
    ///         The threading contract is reads from any thread, writes synchronized by the host. A brain's own blackboard is
    ///         written and read on that brain's thread, and a shared store such as the world blackboard takes its writes at
    ///         the host's sync points while brains only read it mid-cycle. The set of names whose mismatch has been reported
    ///         is the one thing a read can change, and OnTypeMismatch adds to it under a lock so concurrent readers stay safe.
    ///     </para>
    ///     <para>
    ///         Each table allocates on its first write rather than at construction, so a store holds tables only for the
    ///         kinds that have been written to it. A freshly spawned entity, such as a <see cref="Entities.Threat" /> for one
    ///         bullet impact, costs no tables at all until something is written to it, which is what keeps high-churn entities
    ///         cheap to create.
    ///     </para>
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.4.3</seealso>
    class DataStoreBase
    {
    private:
        /// <summary>
        ///     The sink a store reports through until a host or a loader wires one. One instance serves every store, since
        ///     every entity is itself a store and a TraceLogSink holds no state.
        /// </summary>
        static Services::Log::TraceLogSink DefaultLogSink;

        std::unique_ptr<std::unordered_map<Strings::AiString, bool>> _bools;
        std::unique_ptr<std::unordered_map<Strings::AiString, Entities::EntityBase*>> _entities;
        std::unique_ptr<std::unordered_map<Strings::AiString, std::vector<Entities::EntityBase*>*>> _entityLists;
        std::unique_ptr<std::unordered_map<Strings::AiString, float>> _floats;
        std::unique_ptr<std::unordered_map<Strings::AiString, int>> _ints;

        // Port only: the set of warned names together with the lock it is changed under, since C# locks on the set
        // itself and C++ needs a mutex beside it.
        struct MismatchWarnedNameSet
        {
            std::mutex Lock;
            std::unordered_set<Strings::AiString> Names;
        };

        /// <summary>The names whose kind mismatch has already been reported, so each warns once.</summary>
        std::atomic<MismatchWarnedNameSet*> _mismatchWarnedNames{nullptr};

        std::unique_ptr<std::unordered_map<Strings::AiString, Spatial::Rotation>> _rotations;
        std::unique_ptr<std::unordered_map<Strings::AiString, Strings::AiString>> _strings;

        /// <summary>Which kind of value each name holds, pointing at the table it can be read from.</summary>
        std::unique_ptr<std::unordered_map<Strings::AiString, DataStoreValueType>> _valueTypes;

        std::unique_ptr<std::unordered_map<Strings::AiString, Spatial::Vector3>> _vector3s;

    protected:
        // Port only: the protected constructor, which keeps the class abstract as C# declares it.
        DataStoreBase();

    public:
        // Port only: the virtual destructor, which also frees the set of warned names.
        virtual ~DataStoreBase();

        // Port only: the deleted copy, since a store is shared by reference in C#.
        DataStoreBase(const DataStoreBase&) = delete;
        DataStoreBase& operator=(const DataStoreBase&) = delete;

        /// <summary>Where kind mismatches are reported.</summary>
        /// <remarks>
        ///     A loaded brain sets its own blackboard's sink and channel. The host makes the world blackboard and every
        ///     entity itself, so it sets their sinks and channels. The game owns the sink it sets, and keeps it alive longer
        ///     than the store.
        /// </remarks>
        Services::Log::ILogSink& GetLogSink() const;

        void SetLogSink(Services::Log::ILogSink& value);

        /// <summary>What mismatch reports are filed under, usually the owning character.</summary>
        Strings::AiString GetLogChannel() const;

        void SetLogChannel(Strings::AiString value);

        /// <summary>Every name the store holds, each with the kind of value it was written as.</summary>
        /// <remarks>
        ///     <para>
        ///         A view over the index of names and kinds the store already keeps for <see cref="Contains" /> and
        ///         <see cref="Remove" />, so enumerating tracks nothing further and a walk allocates nothing.
        ///     </para>
        ///     <para>
        ///         The values are not enumerated. A reader that wants one calls the typed getter for the kind its entry reports,
        ///         which is what keeps every value inside the table that knows what it is.
        ///     </para>
        /// </remarks>
        DataStoreEntryEnumerator GetEntries() const;

        /// <summary>Reports whether a value has been written under the given name.</summary>
        bool Contains(Strings::AiString name) const;

        /// <summary>Reports which kind of value a name holds.</summary>
        /// <returns>True if the name holds a value.</returns>
        bool TryGetValueType(Strings::AiString name, DataStoreValueType& valueType) const;

        /// <summary>Writes a bool under the given name.</summary>
        void SetBool(Strings::AiString name, bool value);

        /// <summary>Reads the bool written under the given name.</summary>
        /// <returns>True if the name holds a bool.</returns>
        bool TryGetBool(Strings::AiString name, bool& value);

        /// <summary>Writes an int under the given name.</summary>
        void SetInt(Strings::AiString name, int value);

        /// <summary>Reads the int written under the given name.</summary>
        /// <returns>True if the name holds an int.</returns>
        bool TryGetInt(Strings::AiString name, int& value);

        /// <summary>Writes a float under the given name.</summary>
        void SetFloat(Strings::AiString name, float value);

        /// <summary>Reads the float written under the given name.</summary>
        /// <returns>True if the name holds a float.</returns>
        bool TryGetFloat(Strings::AiString name, float& value);

        /// <summary>Writes a string under the given name.</summary>
        void SetString(Strings::AiString name, Strings::AiString value);

        /// <summary>Reads the string written under the given name.</summary>
        /// <returns>True if the name holds a string.</returns>
        bool TryGetString(Strings::AiString name, Strings::AiString& value);

        /// <summary>Writes a vector under the given name.</summary>
        void SetVector3(Strings::AiString name, Spatial::Vector3 value);

        /// <summary>Reads the vector written under the given name.</summary>
        /// <returns>True if the name holds a vector.</returns>
        bool TryGetVector3(Strings::AiString name, Spatial::Vector3& value);

        /// <summary>Writes a rotation under the given name.</summary>
        void SetRotation(Strings::AiString name, Spatial::Rotation value);

        /// <summary>Reads the rotation written under the given name.</summary>
        /// <returns>True if the name holds a rotation.</returns>
        bool TryGetRotation(Strings::AiString name, Spatial::Rotation& value);

        /// <summary>Writes a single entity under the given name.</summary>
        /// <remarks>The game owns the entity, and keeps it alive for as long as the store holds it.</remarks>
        void SetEntity(Strings::AiString name, Entities::EntityBase& value);

        /// <summary>Reads the single entity written under the given name.</summary>
        /// <returns>True if the name holds a single entity.</returns>
        bool TryGetEntity(Strings::AiString name, Entities::EntityBase*& value);

        /// <summary>
        ///     Writes a list of entities under the given name. Stores the list itself rather than a copy, so the host that
        ///     wrote it can add and remove entities in place.
        /// </summary>
        /// <remarks>The game owns the list and the entities in it, and keeps them alive for as long as the store holds it.</remarks>
        void SetEntityList(Strings::AiString name, std::vector<Entities::EntityBase*>& value);

        /// <summary>Reads the list of entities written under the given name.</summary>
        /// <returns>True if the name holds a list of entities.</returns>
        bool TryGetEntityList(Strings::AiString name, std::vector<Entities::EntityBase*>*& value);

        /// <summary>Forgets whatever was written under the given name.</summary>
        /// <returns>True if the name held a value.</returns>
        bool Remove(Strings::AiString name);

        /// <summary>
        ///     Forgets every name in the store. The tables keep their buckets, but a std::unordered_map frees each entry, so
        ///     a pooled store allocates again for every name it refills.
        /// </summary>
        void Clear();

    protected:
        /// <summary>Called when a name is read or written as a kind other than the one it already holds.</summary>
        /// <remarks>
        ///     A data store is in effect global memory, so two unrelated sets of components can end up using the same name. A
        ///     mismatched kind is the most detectable form of that collision. The once-per-name throttle and the warning are this
        ///     method's, so an override that does not call the base replaces both.
        /// </remarks>
        virtual void OnTypeMismatch(
            Strings::AiString name,
            DataStoreValueType storedValueType,
            DataStoreValueType requestedValueType);

    private:
        /// <summary>
        ///     Records the kind a write is about to store under a name, evicting whatever value of another kind the name was
        ///     holding.
        /// </summary>
        void PrepareToSet(Strings::AiString name, DataStoreValueType valueType);

        /// <summary>
        ///     Reports a mismatch when the failed read's name holds a value of another kind, and nothing when the name holds
        ///     no value.
        /// </summary>
        /// <remarks>
        ///     The extra lookup this needs runs only on reads that already failed, so a read that finds its value pays
        ///     nothing and a consideration that expects a miss pays one lookup a cycle.
        /// </remarks>
        void ReportAnyTypeMismatch(Strings::AiString name, DataStoreValueType requestedValueType);

        /// <summary>Removes the value a name holds from the table matching its kind.</summary>
        void RemoveValue(Strings::AiString name, DataStoreValueType valueType);

        // Backing fields of the auto-properties above.
        Services::Log::ILogSink* _logSink = &DefaultLogSink;
        Strings::AiString _logChannel = Strings::AiString::Empty;
    };
}
