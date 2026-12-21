#include "DataStores/DataStoreBase.h"

#include <string>

#include "Porting/Dictionary.h"
#include "Services/Log/LogSinkExtensions.h"

namespace Gaia::Core::DataStores
{
    constinit Services::Log::TraceLogSink DataStoreBase::DefaultLogSink;

    DataStoreBase::DataStoreBase() = default;

    DataStoreBase::~DataStoreBase()
    {
        delete _mismatchWarnedNames.load();
    }

    Services::Log::ILogSink& DataStoreBase::GetLogSink() const
    {
        return *_logSink;
    }

    void DataStoreBase::SetLogSink(Services::Log::ILogSink& value)
    {
        _logSink = &value;
    }

    Strings::AiString DataStoreBase::GetLogChannel() const
    {
        return _logChannel;
    }

    void DataStoreBase::SetLogChannel(Strings::AiString value)
    {
        _logChannel = value;
    }

    DataStoreEntryEnumerator DataStoreBase::GetEntries() const
    {
        return DataStoreEntryEnumerator(_valueTypes.get());
    }

    bool DataStoreBase::Contains(Strings::AiString name) const
    {
        return _valueTypes != nullptr && _valueTypes->contains(name);
    }

    bool DataStoreBase::TryGetValueType(Strings::AiString name, DataStoreValueType& valueType) const
    {
        valueType = {};

        return _valueTypes != nullptr && Porting::TryGetValue(*_valueTypes, name, valueType);
    }

    void DataStoreBase::SetBool(Strings::AiString name, bool value)
    {
        PrepareToSet(name, DataStoreValueType::Bool);

        if (_bools == nullptr)
        {
            _bools = std::make_unique<std::unordered_map<Strings::AiString, bool>>();
        }

        (*_bools)[name] = value;
    }

    bool DataStoreBase::TryGetBool(Strings::AiString name, bool& value)
    {
        if (_bools != nullptr && Porting::TryGetValue(*_bools, name, value))
        {
            return true;
        }

        value = {};
        ReportAnyTypeMismatch(name, DataStoreValueType::Bool);

        return false;
    }

    void DataStoreBase::SetInt(Strings::AiString name, int value)
    {
        PrepareToSet(name, DataStoreValueType::Int);

        if (_ints == nullptr)
        {
            _ints = std::make_unique<std::unordered_map<Strings::AiString, int>>();
        }

        (*_ints)[name] = value;
    }

    bool DataStoreBase::TryGetInt(Strings::AiString name, int& value)
    {
        if (_ints != nullptr && Porting::TryGetValue(*_ints, name, value))
        {
            return true;
        }

        value = {};
        ReportAnyTypeMismatch(name, DataStoreValueType::Int);

        return false;
    }

    void DataStoreBase::SetFloat(Strings::AiString name, float value)
    {
        PrepareToSet(name, DataStoreValueType::Float);

        if (_floats == nullptr)
        {
            _floats = std::make_unique<std::unordered_map<Strings::AiString, float>>();
        }

        (*_floats)[name] = value;
    }

    bool DataStoreBase::TryGetFloat(Strings::AiString name, float& value)
    {
        if (_floats != nullptr && Porting::TryGetValue(*_floats, name, value))
        {
            return true;
        }

        value = {};
        ReportAnyTypeMismatch(name, DataStoreValueType::Float);

        return false;
    }

    void DataStoreBase::SetString(Strings::AiString name, Strings::AiString value)
    {
        PrepareToSet(name, DataStoreValueType::String);

        if (_strings == nullptr)
        {
            _strings = std::make_unique<std::unordered_map<Strings::AiString, Strings::AiString>>();
        }

        (*_strings)[name] = value;
    }

    bool DataStoreBase::TryGetString(Strings::AiString name, Strings::AiString& value)
    {
        if (_strings != nullptr && Porting::TryGetValue(*_strings, name, value))
        {
            return true;
        }

        value = {};
        ReportAnyTypeMismatch(name, DataStoreValueType::String);

        return false;
    }

    void DataStoreBase::SetVector3(Strings::AiString name, Spatial::Vector3 value)
    {
        PrepareToSet(name, DataStoreValueType::Vector3);

        if (_vector3s == nullptr)
        {
            _vector3s = std::make_unique<std::unordered_map<Strings::AiString, Spatial::Vector3>>();
        }

        (*_vector3s)[name] = value;
    }

    bool DataStoreBase::TryGetVector3(Strings::AiString name, Spatial::Vector3& value)
    {
        if (_vector3s != nullptr && Porting::TryGetValue(*_vector3s, name, value))
        {
            return true;
        }

        value = {};
        ReportAnyTypeMismatch(name, DataStoreValueType::Vector3);

        return false;
    }

    void DataStoreBase::SetRotation(Strings::AiString name, Spatial::Rotation value)
    {
        PrepareToSet(name, DataStoreValueType::Rotation);

        if (_rotations == nullptr)
        {
            _rotations = std::make_unique<std::unordered_map<Strings::AiString, Spatial::Rotation>>();
        }

        (*_rotations)[name] = value;
    }

    bool DataStoreBase::TryGetRotation(Strings::AiString name, Spatial::Rotation& value)
    {
        if (_rotations != nullptr && Porting::TryGetValue(*_rotations, name, value))
        {
            return true;
        }

        value = {};
        ReportAnyTypeMismatch(name, DataStoreValueType::Rotation);

        return false;
    }

    void DataStoreBase::SetEntity(Strings::AiString name, Entities::EntityBase& value)
    {
        PrepareToSet(name, DataStoreValueType::Entity);

        if (_entities == nullptr)
        {
            _entities = std::make_unique<std::unordered_map<Strings::AiString, Entities::EntityBase*>>();
        }

        (*_entities)[name] = &value;
    }

    bool DataStoreBase::TryGetEntity(Strings::AiString name, Entities::EntityBase*& value)
    {
        if (_entities != nullptr && Porting::TryGetValue(*_entities, name, value))
        {
            return true;
        }

        value = nullptr;
        ReportAnyTypeMismatch(name, DataStoreValueType::Entity);

        return false;
    }

    void DataStoreBase::SetEntityList(Strings::AiString name, std::vector<Entities::EntityBase*>& value)
    {
        PrepareToSet(name, DataStoreValueType::EntityList);

        if (_entityLists == nullptr)
        {
            _entityLists =
                std::make_unique<std::unordered_map<Strings::AiString, std::vector<Entities::EntityBase*>*>>();
        }

        (*_entityLists)[name] = &value;
    }

    bool DataStoreBase::TryGetEntityList(Strings::AiString name, std::vector<Entities::EntityBase*>*& value)
    {
        if (_entityLists != nullptr && Porting::TryGetValue(*_entityLists, name, value))
        {
            return true;
        }

        value = nullptr;
        ReportAnyTypeMismatch(name, DataStoreValueType::EntityList);

        return false;
    }

    bool DataStoreBase::Remove(Strings::AiString name)
    {
        DataStoreValueType valueType;

        if (_valueTypes == nullptr || !Porting::TryGetValue(*_valueTypes, name, valueType))
        {
            return false;
        }

        RemoveValue(name, valueType);
        _valueTypes->erase(name);

        return true;
    }

    void DataStoreBase::Clear()
    {
        if (_valueTypes != nullptr)
        {
            _valueTypes->clear();
        }

        if (MismatchWarnedNameSet* mismatchWarnedNames = _mismatchWarnedNames.load())
        {
            mismatchWarnedNames->Names.clear();
        }

        if (_bools != nullptr)
        {
            _bools->clear();
        }

        if (_ints != nullptr)
        {
            _ints->clear();
        }

        if (_floats != nullptr)
        {
            _floats->clear();
        }

        if (_strings != nullptr)
        {
            _strings->clear();
        }

        if (_vector3s != nullptr)
        {
            _vector3s->clear();
        }

        if (_rotations != nullptr)
        {
            _rotations->clear();
        }

        if (_entities != nullptr)
        {
            _entities->clear();
        }

        if (_entityLists != nullptr)
        {
            _entityLists->clear();
        }
    }

    void DataStoreBase::OnTypeMismatch(
        Strings::AiString name,
        DataStoreValueType storedValueType,
        DataStoreValueType requestedValueType)
    {
        // The sink is asked before the name is added to the set, so a mismatch met while the sink filtered warnings
        // is still reported once the sink shows them.
        if (!GetLogSink().IsEnabled(Services::Log::LogSeverity::Warning))
        {
            return;
        }

        // Reads may run concurrently under the store's threading contract, and a failed read lands here, so the set
        // of names whose mismatch has been reported is installed with a compare-exchange and changed under its own
        // lock.
        if (_mismatchWarnedNames.load() == nullptr)
        {
            MismatchWarnedNameSet* expected = nullptr;
            MismatchWarnedNameSet* installed = new MismatchWarnedNameSet();

            if (!_mismatchWarnedNames.compare_exchange_strong(expected, installed))
            {
                // Port only: the set another reader installed first wins, and this one is freed, where C# leaves it to
                // the garbage collector.
                delete installed;
            }
        }

        {
            MismatchWarnedNameSet* mismatchWarnedNames = _mismatchWarnedNames.load();
            std::lock_guard<std::mutex> lock(mismatchWarnedNames->Lock);

            if (!mismatchWarnedNames->Names.insert(name).second)
            {
                return;
            }
        }

        Services::Log::LogWarning(GetLogSink(), GetLogChannel(),
                                  "the " + name.GetText() + " name was written as " +
                                      std::string(ToString(storedValueType)) + " and used as " +
                                      std::string(ToString(requestedValueType)));
    }

    void DataStoreBase::PrepareToSet(Strings::AiString name, DataStoreValueType valueType)
    {
        if (_valueTypes == nullptr)
        {
            _valueTypes = std::make_unique<std::unordered_map<Strings::AiString, DataStoreValueType>>();
        }

        DataStoreValueType storedValueType;

        if (Porting::TryGetValue(*_valueTypes, name, storedValueType) && storedValueType != valueType)
        {
            // The old value has to go, or the name would sit in two tables at once and _valueTypes could only
            // point at one of them.
            OnTypeMismatch(name, storedValueType, valueType);
            RemoveValue(name, storedValueType);
        }

        (*_valueTypes)[name] = valueType;
    }

    void DataStoreBase::ReportAnyTypeMismatch(Strings::AiString name, DataStoreValueType requestedValueType)
    {
        DataStoreValueType storedValueType;

        // In the C#, a Stryker directive stands here, turning off a mutant of an out variable's condition used after the
        // if, which does not compile. The C++ declares the local before the if, and Stryker does not run on it.
        if (_valueTypes == nullptr || !Porting::TryGetValue(*_valueTypes, name, storedValueType))
        {
            return;
        }

        OnTypeMismatch(name, storedValueType, requestedValueType);
    }

    void DataStoreBase::RemoveValue(Strings::AiString name, DataStoreValueType valueType)
    {
        switch (valueType)
        {
            case DataStoreValueType::Bool:
                if (_bools != nullptr)
                {
                    _bools->erase(name);
                }
                break;
            case DataStoreValueType::Int:
                if (_ints != nullptr)
                {
                    _ints->erase(name);
                }
                break;
            case DataStoreValueType::Float:
                if (_floats != nullptr)
                {
                    _floats->erase(name);
                }
                break;
            case DataStoreValueType::String:
                if (_strings != nullptr)
                {
                    _strings->erase(name);
                }
                break;
            case DataStoreValueType::Vector3:
                if (_vector3s != nullptr)
                {
                    _vector3s->erase(name);
                }
                break;
            case DataStoreValueType::Rotation:
                if (_rotations != nullptr)
                {
                    _rotations->erase(name);
                }
                break;
            case DataStoreValueType::Entity:
                if (_entities != nullptr)
                {
                    _entities->erase(name);
                }
                break;
            case DataStoreValueType::EntityList:
                if (_entityLists != nullptr)
                {
                    _entityLists->erase(name);
                }
                break;
        }
    }
}
