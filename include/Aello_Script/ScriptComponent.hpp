/**
 * @file ScriptComponent.hpp
 * @author Shodan
 * @brief ECS component naming the behavior an entity runs, plus its authored
 *        [Parameter] field values
 * @version 0.2
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <Aello/ECS/IComponent.hpp>
#include <Aello/ECS/Reflect.hpp>
#include <Aello/ECS/ReflectMarkers.hpp>

#include <glm/glm.hpp>

#include <string>
#include <variant>
#include <vector>

namespace Aello::Script {

/// @brief The .NET field type a script's [Parameter] field can carry
/// @note The numeric values are the ABI contract with the managed side. See
///       describePropertyAt() in ManagedApi.hpp. Keep both in sync.
/// @ingroup cpp_api
enum class ScriptPropertyType {
    Bool = 0,
    Int = 1,
    Float = 2,
    String = 3,
    Vector3 = 4,
    /// @brief A reference to another entity, authored as its persistent id.
    ///        The id resolves to a live Entity when the property is applied.
    EntityRef = 5,
};

/// @brief One authored value for a script's [Parameter] field
/// @details ManagedBehavior::onCreate() applies it to the managed instance
///          right after creation, before OnCreate runs.
/// @ingroup cpp_api
struct ScriptProperty {
    /// @brief The value for Bool, Int, Float, or Vector3. For String, the
    ///        string. For EntityRef, the referenced entity's persistent id as
    ///        a string.
    using ValueType = std::variant<bool, int, float, std::string, glm::vec3>;

    std::string name;
    ScriptPropertyType type = ScriptPropertyType::Float;
    ValueType value;
};

/// @brief One of a behavior's [Parameter] fields, described without a
///        particular entity, for the editor property picker
/// @ingroup cpp_api
struct PropertyDescriptor {
    std::string name;
    ScriptPropertyType type;
    /// @brief The field's C# default, stringified like the <Property value="...">
    ///        XML. Empty for a native behavior or an EntityRef field.
    std::string defaultValue;
};

/// @brief Parses a <Property value="..."> string into a ScriptProperty::ValueType
/// @details An unparseable string gives the type's zero value.
/// @param type The property's declared type
/// @param text The stringified value
/// @return The typed value
ScriptProperty::ValueType scriptPropertyValueFromString(ScriptPropertyType type, const std::string& text);

/// @brief An entity with this component runs the named behavior each frame
/// @details The active IScriptBackend resolves `script`: NativeScriptBackend
///          as a BehaviorRegistry key, ManagedScriptBackend as a C# Script
///          subclass name. `properties` holds the authored values for that
///          script's [Parameter] fields.
/// @ingroup entity_components
struct AELLO_REFLECT ScriptComponent : IComponent {
    std::string script;
    AELLO_IGNORE std::vector<ScriptProperty> properties;
};

} // namespace Aello::Script

#ifndef AELLO_METAGEN
#include <Aello_Script/Generated/ScriptComponent.reflect.hpp>
#endif
