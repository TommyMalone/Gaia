#pragma once

#include <array>
#include <string_view>

#include "Porting/EnumerationEntry.h"

namespace Gaia::Core::Factories
{
    /// <summary>The kinds of value an attribute is read as, which is what a tool edits it as.</summary>
    /// <remarks>
    ///     The first seven are the typed accessors of <see cref="Specifications.SpecificationNode" />, ReadBool through
    ///     ReadRotation. An Enumeration is read as one of a fixed set of names, which
    ///     <see cref="AttributeDescription.GetChoices" /> lists. A VariableName is the name of a value on a data store, which
    ///     <see cref="AttributeDescription.GetVariableKind" /> says the kind of.
    /// </remarks>
    enum class AttributeKind
    {
        Bool,
        Int,
        Float,
        String,
        Vector2,
        Vector3,
        Rotation,
        Enumeration,
        VariableName,
    };

    // Port only: AttributeKindNames, every value of AttributeKind with the name C# gives it, in declaration order. The
    // one place a new value is added, read by ToString and by EnumerationTable.
    inline constexpr std::array<Porting::EnumerationEntry<AttributeKind>, 9> AttributeKindNames{{
        {AttributeKind::Bool, "Bool"},
        {AttributeKind::Int, "Int"},
        {AttributeKind::Float, "Float"},
        {AttributeKind::String, "String"},
        {AttributeKind::Vector2, "Vector2"},
        {AttributeKind::Vector3, "Vector3"},
        {AttributeKind::Rotation, "Rotation"},
        {AttributeKind::Enumeration, "Enumeration"},
        {AttributeKind::VariableName, "VariableName"},
    }};

    // Port only: DescribeEnumeration(AttributeKind), what C# reflection tells about the enum, found by
    // argument-dependent lookup where EnumerationTable reads it.
    constexpr Porting::EnumerationDefinition<AttributeKind, 9> DescribeEnumeration(AttributeKind)
    {
        return {"AttributeKind", false, AttributeKindNames};
    }

    // Port only: ToString(AttributeKind), the name C# prints for an enum value.
    std::string_view ToString(AttributeKind value);
}
