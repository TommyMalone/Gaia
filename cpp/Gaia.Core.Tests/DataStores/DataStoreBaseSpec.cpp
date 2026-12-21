#include <memory>
#include <string>
#include <vector>

#include <doctest.h>

#include <Blackboards/BrainBlackboard.h>
#include <DataStores/DataStoreBase.h>
#include <DataStores/DataStoreEntry.h>
#include <DataStores/DataStoreValueType.h>
#include <Entities/EntityBase.h>
#include <Porting/EnumerationNames.h>
#include <Services/Log/ILogSink.h>
#include <Spatial/Rotation.h>
#include <Spatial/Vector3.h>
#include <Strings/AiString.h>

#include "Helpers/AllocationCounter.h"
#include "Helpers/RecordingLogSink.h"
#include "Helpers/SpecSupport.h"
#include "Helpers/StubDataStore.h"
#include "Helpers/StubEntity.h"

namespace Gaia::Core::Tests::DataStores
{
    using namespace Gaia::Core::DataStores;
    using Gaia::Core::Blackboards::BrainBlackboard;
    using Gaia::Core::Entities::EntityBase;
    using Gaia::Core::Services::Log::ILogSink;
    using Gaia::Core::Services::Log::LogSeverity;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Strings::AiString;
    using Gaia::Core::Tests::Helpers::AllocationCounter;
    using Gaia::Core::Tests::Helpers::RecordingLogSink;
    using Gaia::Core::Tests::Helpers::StringList;
    using Gaia::Core::Tests::Helpers::StubDataStore;
    using Gaia::Core::Tests::Helpers::StubEntity;

    /// <summary>Covers how a <see cref="DataStoreBase" /> holds named values, the part every blackboard and entity shares.</summary>
    class DataStoreBaseSpec
    {
    public:
        DataStoreBaseSpec()
        {
            BuildDataStore();
        }

        void BuildDataStore()
        {
            _dataStore = std::make_unique<StubDataStore>();
            _guard = std::make_unique<StubEntity>("Guard");

            // The tests about mismatch reports read them off a store wired to the fixture's sink.
            _logSink = std::make_unique<RecordingLogSink>();
            _warningStore = std::make_unique<BrainBlackboard>();
            _warningStore->SetLogSink(*_logSink);
            _warningStore->SetLogChannel("Guard");
        }

    protected:
        /// <summary>
        ///     Every kind a store holds, read from the enumeration. Write and TryRead below name each kind, so a kind added
        ///     later fails the tests that walk the kinds until both learn it.
        /// </summary>
        // Port: Enum.GetValues is Porting::GetEnumValues over the enum's table of names, a constexpr table set before any
        // code runs, so a kind added to the enumeration and its table is walked here too.
        static inline const std::vector<DataStoreValueType> ValueTypes =
            Gaia::Core::Porting::GetEnumValues(DescribeEnumeration(DataStoreValueType()));

        std::unique_ptr<StubDataStore> _dataStore;
        std::unique_ptr<StubEntity> _guard;

        std::unique_ptr<RecordingLogSink> _logSink;
        std::unique_ptr<BrainBlackboard> _warningStore;

        // Port only: the lists a Write of an entity list hands the store, kept here because the store holds a list
        // rather than owning it, as the garbage collector keeps a C# list alive for as long as the store holds it.
        std::vector<std::unique_ptr<std::vector<EntityBase*>>> _writtenLists;

        /// <summary>Walks the fixture's store and describes each entry as its name and the kind it reports.</summary>
        /// <remarks>
        ///     A dictionary decides the order its names come out in, which the store does not promise, so the tests that hold
        ///     several entries compare these as a set.
        /// </remarks>
        std::vector<std::string> ListEntries()
        {
            std::vector<std::string> entries;

            for (DataStoreEntryEnumerator walk = _dataStore->GetEntries(); walk.MoveNext();)
            {
                DataStoreEntry entry = walk.GetCurrent();
                entries.push_back(entry.GetName().GetText() + " " + std::string(ToString(entry.GetValueType())));
            }

            return entries;
        }

        /// <summary>Writes a value of the given kind under the name, the same value for every name of that kind.</summary>
        void Write(DataStoreBase& dataStore, AiString name, DataStoreValueType valueType)
        {
            switch (valueType)
            {
                case DataStoreValueType::Bool:
                    dataStore.SetBool(name, true);
                    break;
                case DataStoreValueType::Int:
                    dataStore.SetInt(name, 7);
                    break;
                case DataStoreValueType::Float:
                    dataStore.SetFloat(name, 0.5f);
                    break;
                case DataStoreValueType::String:
                    dataStore.SetString(name, "Enemy");
                    break;
                case DataStoreValueType::Vector3:
                    dataStore.SetVector3(name, Vector3::Zero);
                    break;
                case DataStoreValueType::Rotation:
                    dataStore.SetRotation(name, Rotation::Identity);
                    break;
                case DataStoreValueType::Entity:
                    dataStore.SetEntity(name, *_guard);
                    break;
                case DataStoreValueType::EntityList:
                    _writtenLists.push_back(std::make_unique<std::vector<EntityBase*>>(std::vector<EntityBase*>{_guard.get()}));
                    std::vector<EntityBase*>& targets = *_writtenLists.back();
                    dataStore.SetEntityList(name, targets);
                    break;
            }
        }

        /// <summary>Reads the name through the getter of the given kind and reports whether the read found a value.</summary>
        static bool TryRead(DataStoreBase& dataStore, AiString name, DataStoreValueType valueType)
        {
            bool boolValue;
            int intValue;
            float floatValue;
            AiString stringValue;
            Vector3 vector3Value;
            Rotation rotationValue;
            EntityBase* entityValue;
            std::vector<EntityBase*>* entityListValue;

            switch (valueType)
            {
                case DataStoreValueType::Bool:
                    return dataStore.TryGetBool(name, boolValue);
                case DataStoreValueType::Int:
                    return dataStore.TryGetInt(name, intValue);
                case DataStoreValueType::Float:
                    return dataStore.TryGetFloat(name, floatValue);
                case DataStoreValueType::String:
                    return dataStore.TryGetString(name, stringValue);
                case DataStoreValueType::Vector3:
                    return dataStore.TryGetVector3(name, vector3Value);
                case DataStoreValueType::Rotation:
                    return dataStore.TryGetRotation(name, rotationValue);
                case DataStoreValueType::Entity:
                    return dataStore.TryGetEntity(name, entityValue);
                default:
                    return dataStore.TryGetEntityList(name, entityListValue);
            }
        }

        /// <summary>A sink that drops every entry below its threshold, as a console filtering by severity does.</summary>
        class ThresholdLogSink final : public ILogSink
        {
        private:
            std::vector<std::string> _entries;

        public:
            /// <summary>The least severe entry the sink shows.</summary>
            LogSeverity GetThreshold() const
            {
                return _threshold;
            }

            void SetThreshold(LogSeverity value)
            {
                _threshold = value;
            }

            /// <summary>The entries shown, each one line of severity, channel, and message.</summary>
            const std::vector<std::string>& GetEntries() const
            {
                return _entries;
            }

            /// <summary>True for a severity at or above the threshold.</summary>
            bool IsEnabled(LogSeverity severity) override
            {
                return severity >= GetThreshold();
            }

            /// <summary>Records the entry if its severity is at or above the threshold, and drops it otherwise.</summary>
            void Write(LogSeverity severity, AiString channel, std::string_view message) override
            {
                if (IsEnabled(severity))
                {
                    _entries.push_back(std::string(ToString(severity)) + " " + channel.GetText() + " " +
                                       std::string(message));
                }
            }

        private:
            // Backing field of the auto-property above.
            LogSeverity _threshold{};
        };
    };

    TEST_SUITE("DataStoreBaseSpec")
    {
        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ReportsABoolItWasGiven")
        {
            _dataStore->SetBool("IsOfficer", true);

            bool isOfficer;
            CHECK(_dataStore->TryGetBool("IsOfficer", isOfficer) == true);
            CHECK(isOfficer == true);
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ReportsAnIntItWasGiven")
        {
            _dataStore->SetInt("AmmoCount", 7);

            int ammoCount;
            CHECK(_dataStore->TryGetInt("AmmoCount", ammoCount) == true);
            CHECK(ammoCount == 7);
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ReportsAFloatItWasGiven")
        {
            _dataStore->SetFloat("Health", 0.5f);

            float health;
            CHECK(_dataStore->TryGetFloat("Health", health) == true);
            CHECK(health == 0.5f);
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ReportsAStringItWasGiven")
        {
            _dataStore->SetString("Side", "Enemy");

            AiString side;
            CHECK(_dataStore->TryGetString("Side", side) == true);
            CHECK(side.GetText() == "Enemy");
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ReportsAVectorItWasGiven")
        {
            Vector3 lastKnownPosition(1.0f, 2.0f, 3.0f);

            _dataStore->SetVector3("LastKnownPosition", lastKnownPosition);

            Vector3 storedPosition;
            CHECK(_dataStore->TryGetVector3("LastKnownPosition", storedPosition) == true);
            CHECK(storedPosition == lastKnownPosition);
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ReportsARotationItWasGiven")
        {
            Rotation facing = Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f);

            _dataStore->SetRotation("Facing", facing);

            Rotation storedFacing;
            CHECK(_dataStore->TryGetRotation("Facing", storedFacing) == true);
            CHECK(storedFacing == facing);
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ReportsAnEntityItWasGiven")
        {
            _dataStore->SetEntity("SnipeTarget", *_guard);

            EntityBase* storedTarget;
            CHECK(_dataStore->TryGetEntity("SnipeTarget", storedTarget) == true);

            // The store holds the entity itself rather than a copy of what it contained.
            CHECK(storedTarget == _guard.get());
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ReportsAnEntityListItWasGiven")
        {
            StubEntity firstTarget("Guard");
            StubEntity secondTarget("Officer");

            std::vector<EntityBase*> targets{&firstTarget, &secondTarget};

            _dataStore->SetEntityList("SnipeTargets", targets);

            std::vector<EntityBase*>* storedTargets;
            CHECK(_dataStore->TryGetEntityList("SnipeTargets", storedTargets) == true);

            // The host fills the list in place, so the store has to hold the list rather than a copy of it.
            CHECK(storedTargets == &targets);
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ReportsAMissForANameItWasNeverGiven")
        {
            AiString side;

            CHECK(_dataStore->Contains("Side") == false);
            CHECK(_dataStore->TryGetString("Side", side) == false);

            CHECK(_dataStore->GetTypeMismatches().empty());
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "LeavesTheEmptyStringForANameItHoldsNoStringUnder")
        {
            AiString target;
            bool isFound = _dataStore->TryGetString("Target", target);

            CHECK(isFound == false);
            CHECK(target == AiString::Empty);
            CHECK(target.IsEmpty() == true);
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ReportsAPlainMissForANameItDoesNotHold")
        {
            // Each read misses on a store that has had a name written to it, so its index of names and kinds exists. What
            // makes the read a plain miss rather than a mismatch is that the index holds nothing under the name. The stub
            // store records every mismatch it is told of and the warning store warns of each, so a mismatch would show in
            // the stub's record or the warning store's sink, and both stay empty.
            DataStoreBase* dataStores[] = {_dataStore.get(), _warningStore.get()};

            for (DataStoreBase* dataStore : dataStores)
            {
                AiString side;
                int ammoCount;
                float health;

                dataStore->SetFloat("Health", 0.5f);
                CHECK_MESSAGE(dataStore->TryGetString("Side", side) == false, "a name never written, beside one that was");

                dataStore->SetInt("AmmoCount", 7);
                dataStore->Remove("AmmoCount");
                CHECK_MESSAGE(dataStore->TryGetInt("AmmoCount", ammoCount) == false, "a name removed");

                dataStore->Clear();
                CHECK_MESSAGE(dataStore->TryGetFloat("Health", health) == false, "a name forgotten by Clear");
            }

            CHECK(_dataStore->GetTypeMismatches().empty());
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "KeepsTheMostRecentValueWrittenUnderAName")
        {
            _dataStore->SetFloat("Health", 0.5f);
            _dataStore->SetFloat("Health", 0.25f);

            float health;
            CHECK(_dataStore->TryGetFloat("Health", health) == true);
            CHECK(health == 0.25f);
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "KeepsEveryNameWrittenAsTheSameKind")
        {
            // Each kind's table is made on the first write of that kind, so a second name is what shows a later write adds
            // to that table rather than replacing it.
            for (DataStoreValueType valueType : ValueTypes)
            {
                AiString firstName = "First" + std::string(ToString(valueType));
                AiString secondName = "Second" + std::string(ToString(valueType));

                Write(*_dataStore, firstName, valueType);
                Write(*_dataStore, secondName, valueType);

                CHECK_MESSAGE(TryRead(*_dataStore, firstName, valueType) == true, firstName.GetText());
                CHECK_MESSAGE(TryRead(*_dataStore, secondName, valueType) == true, secondName.GetText());
            }
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "MatchesNamesWithoutRegardToCase")
        {
            // An AiString is hashed from its lower cased text, so matching ignores case without a comparer.
            _dataStore->SetString("Side", "Enemy");

            AiString side;
            CHECK(_dataStore->TryGetString("side", side) == true);
            CHECK(side.GetText() == "Enemy");

            CHECK(_dataStore->Contains("SIDE") == true);
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ReportsWhichKindOfValueANameHolds")
        {
            _dataStore->SetFloat("Health", 0.5f);

            DataStoreValueType valueType;
            DataStoreValueType sideValueType;
            CHECK(_dataStore->TryGetValueType("Health", valueType) == true);
            CHECK(valueType == DataStoreValueType::Float);

            CHECK(_dataStore->TryGetValueType("Side", sideValueType) == false);
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ReportsTheKindOfANameOfEveryKind")
        {
            for (DataStoreValueType valueType : ValueTypes)
            {
                AiString name = std::string(ToString(valueType));

                Write(*_dataStore, name, valueType);

                DataStoreValueType reportedValueType;
                CHECK_MESSAGE(_dataStore->Contains(name) == true, name.GetText());
                CHECK_MESSAGE(_dataStore->TryGetValueType(name, reportedValueType) == true, name.GetText());
                CHECK_MESSAGE(reportedValueType == valueType, name.GetText());
            }
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "EnumeratesEveryNameItHoldsWithTheKindItWasWrittenAs")
        {
            _dataStore->SetBool("IsOfficer", true);
            _dataStore->SetFloat("Health", 0.5f);
            _dataStore->SetString("Side", "Enemy");

            CHECK(Helpers::IsEquivalentTo(ListEntries(), StringList{"IsOfficer Bool", "Health Float", "Side String"}));
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "EnumeratesNothingWhenNothingHasBeenWritten")
        {
            CHECK(ListEntries().empty());
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ReportsAMismatchWhenANameIsReadAsTheWrongKind")
        {
            _dataStore->SetFloat("Health", 0.5f);

            AiString health;
            CHECK(_dataStore->TryGetString("Health", health) == false);
            CHECK(_dataStore->GetTypeMismatches() == StringList{"Health Float String"});
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ReportsAMissAndAWarningWhenANameIsReadAsAnyOtherKind")
        {
            // A store warns about a name once, so each pair of kinds is read under a name of its own.
            std::vector<std::string> expectedWarnings;

            for (DataStoreValueType writtenValueType : ValueTypes)
            {
                for (DataStoreValueType readValueType : ValueTypes)
                {
                    if (readValueType == writtenValueType)
                    {
                        continue;
                    }

                    AiString name = std::string(ToString(writtenValueType)) + "ReadAs" + std::string(ToString(readValueType));

                    Write(*_warningStore, name, writtenValueType);

                    CHECK_MESSAGE(TryRead(*_warningStore, name, readValueType) == false, name.GetText());
                    expectedWarnings.push_back("Warning Guard the " + name.GetText() + " name was written as " +
                                               std::string(ToString(writtenValueType)) + " and used as " +
                                               std::string(ToString(readValueType)));
                }
            }

            CHECK(_logSink->GetEntries() == expectedWarnings);
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ReplacesTheValueWhenANameIsWrittenAsADifferentKind")
        {
            _dataStore->SetFloat("Health", 0.5f);
            _dataStore->SetString("Health", "Wounded");

            DataStoreValueType valueType;
            float health;
            CHECK(_dataStore->TryGetValueType("Health", valueType) == true);
            CHECK(valueType == DataStoreValueType::String);

            // The float has to be gone. Otherwise the name would hold a value in two typed tables at once, with the
            // recorded value type pointing at only one of them.
            CHECK(_dataStore->TryGetFloat("Health", health) == false);

            CHECK(_dataStore->GetTypeMismatches() == StringList{"Health Float String", "Health String Float"});
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ForgetsANameThatWasRemoved")
        {
            _dataStore->SetFloat("Health", 0.5f);

            float health;
            CHECK(_dataStore->Remove("Health") == true);
            CHECK(_dataStore->Contains("Health") == false);
            CHECK(_dataStore->TryGetFloat("Health", health) == false);

            // The name is gone rather than left behind holding a stale kind.
            CHECK(_dataStore->GetTypeMismatches().empty());
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ForgetsANameOfEveryKindThatWasRemoved")
        {
            // A write of another kind evicts the old value the way Remove does, so each kind is checked after a Remove and
            // after a write of another kind.
            for (DataStoreValueType valueType : ValueTypes)
            {
                AiString removedName = "Removed" + std::string(ToString(valueType));
                AiString rewrittenName = "Rewritten" + std::string(ToString(valueType));
                DataStoreValueType otherValueType = valueType == DataStoreValueType::Bool
                                                        ? DataStoreValueType::Int
                                                        : DataStoreValueType::Bool;

                Write(*_dataStore, removedName, valueType);
                _dataStore->Remove(removedName);

                Write(*_dataStore, rewrittenName, valueType);
                Write(*_dataStore, rewrittenName, otherValueType);

                CHECK_MESSAGE(TryRead(*_dataStore, removedName, valueType) == false, removedName.GetText());
                CHECK_MESSAGE(TryRead(*_dataStore, rewrittenName, valueType) == false, rewrittenName.GetText());
            }
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "StopsEnumeratingANameThatWasRemoved")
        {
            _dataStore->SetFloat("Health", 0.5f);
            _dataStore->SetInt("AmmoCount", 7);

            _dataStore->Remove("Health");

            CHECK(ListEntries() == StringList{"AmmoCount Int"});
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ReportsThatANameItNeverHeldCouldNotBeRemoved")
        {
            CHECK(_dataStore->Remove("Health") == false);
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ForgetsEveryNameWhenCleared")
        {
            _dataStore->SetBool("IsOfficer", true);
            _dataStore->SetEntity("SnipeTarget", *_guard);

            _dataStore->Clear();

            CHECK(_dataStore->Contains("IsOfficer") == false);
            CHECK(_dataStore->Contains("SnipeTarget") == false);

            _dataStore->SetFloat("SnipeTarget", 1.0f);
            CHECK(_dataStore->GetTypeMismatches().empty());
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "ForgetsEveryValueOfEveryKindWhenCleared")
        {
            // A pooled store is cleared and handed to its next character, which must read back nothing the last one wrote.
            for (DataStoreValueType valueType : ValueTypes)
            {
                Write(*_dataStore, std::string(ToString(valueType)), valueType);
            }

            _dataStore->Clear();

            for (DataStoreValueType valueType : ValueTypes)
            {
                CHECK_MESSAGE(TryRead(*_dataStore, std::string(ToString(valueType)), valueType) == false,
                              std::string(ToString(valueType)));
            }
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "AllocatesNoTablesUntilSomethingIsWritten")
        {
            // The bound sits far below the cost of nine eager dictionaries and comfortably above the bare instance, so the
            // test fails if the tables move back to construction. A high-churn entity, such as a Threat per bullet impact,
            // is what the lazy tables exist for.
            const int storeCount = 1000;
            const long long bytesPerStoreBound = 200;

            // Port only: each store is freed as soon as it is made, which the garbage collector does for C#.
            delete new StubDataStore();

            std::size_t bytesBefore = AllocationCounter::GetAllocatedBytes();

            for (int index = 0; index < storeCount; index++)
            {
                delete new StubDataStore();
            }

            long long allocatedBytes = static_cast<long long>(AllocationCounter::GetAllocatedBytes() - bytesBefore);

            CHECK(allocatedBytes < storeCount * bytesPerStoreBound);
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "WarnsExactlyOnceWhenANameIsAskedForAsAnotherKind")
        {
            _warningStore->SetInt("Ammo", 3);

            float ammo;
            CHECK(_warningStore->TryGetFloat("Ammo", ammo) == false);
            CHECK(_warningStore->TryGetFloat("Ammo", ammo) == false);
            CHECK_MESSAGE((_logSink->GetEntries() ==
                           StringList{
                               "Warning Guard the Ammo name was written as Int and used as Float",
                           }),
                          "each name warns once");
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "WarnsWhenAWriteChangesANamesKind")
        {
            _warningStore->SetInt("Ammo", 3);
            _warningStore->SetFloat("Ammo", 0.5f);

            CHECK(_logSink->GetEntries() == StringList{
                                                "Warning Guard the Ammo name was written as Int and used as Float",
                                            });
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "WarnsAgainAboutAMismatchedNameAfterBeingCleared")
        {
            // A pooled store is cleared for its next character, whose mismatch under the same name is a new one.
            float ammo;

            _warningStore->SetInt("Ammo", 3);
            _warningStore->TryGetFloat("Ammo", ammo);

            _warningStore->Clear();

            _warningStore->SetInt("Ammo", 3);
            _warningStore->TryGetFloat("Ammo", ammo);

            CHECK(_logSink->GetEntries() == StringList{
                                                "Warning Guard the Ammo name was written as Int and used as Float",
                                                "Warning Guard the Ammo name was written as Int and used as Float",
                                            });
        }

        TEST_CASE_FIXTURE(DataStoreBaseSpec, "WarnsAboutAMismatchMetWhileItsSinkFilteredWarningsOnceTheSinkShowsThem")
        {
            // A host debugging its game lowers its sink's threshold to see the warnings it had been filtering. The mismatch
            // met while they were filtered was never reported, so it is still owed its one warning.
            ThresholdLogSink logSink;
            logSink.SetThreshold(LogSeverity::Error);
            BrainBlackboard store;
            store.SetLogSink(logSink);
            store.SetLogChannel("Guard");

            float ammo;

            store.SetInt("Ammo", 3);
            store.TryGetFloat("Ammo", ammo);

            logSink.SetThreshold(LogSeverity::Warning);
            store.TryGetFloat("Ammo", ammo);
            store.TryGetFloat("Ammo", ammo);

            CHECK(logSink.GetEntries() == StringList{
                                              "Warning Guard the Ammo name was written as Int and used as Float",
                                          });
        }
    }
}
