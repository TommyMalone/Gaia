#include "DataStores/DataStoreValueType.h"

namespace Gaia::Core::DataStores
{
    std::string_view ToString(DataStoreValueType value)
    {
        switch (value)
        {
            case DataStoreValueType::Bool:
                return "Bool";
            case DataStoreValueType::Int:
                return "Int";
            case DataStoreValueType::Float:
                return "Float";
            case DataStoreValueType::String:
                return "String";
            case DataStoreValueType::Vector3:
                return "Vector3";
            case DataStoreValueType::Rotation:
                return "Rotation";
            case DataStoreValueType::Entity:
                return "Entity";
            case DataStoreValueType::EntityList:
                return "EntityList";
        }

        return "";
    }
}
