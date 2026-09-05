/**
 * @file ScriptComponent.hpp
 * @author Shodan
 * @brief ECS component naming the behavior an entity runs, plus its authored
 *        [Serialized] field values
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

/// @brief The .NET field type a script's [Serialized] field can carry
/// @note Numeric values are the ABI contract with the managed side; see
///       ManagedApi.hpp's describePropertyAt() doc comment. Keep both in sync.
/// @ingroup cpp_api
enum class ScriptPropertyType {
    Bool = 0,
    Int = 1,
    Float = 2,
    String = 3,
    Vector3 = 4,
    /// @brief A reference to another entity, authored as its persistent id
    ///        (see EntityIdComponent.hpp/findEntityById(); every entity has
    ///        one, unlike a name), resolved to a live Entity when the
    ///        property is applied, not when it's authored
    EntityRef = 5,
};

/// @brief One authored value for a script's [Serialized] field, applied to the
///        managed instance right after it's created, before OnCreate runs;
///        see ManagedBehavior::onCreate()
/// @ingroup cpp_api
struct ScriptProperty {
    /// @brief Holds the value directly for Bool/Int/Float/Vector3; for String
    ///        it holds the string itself, and for EntityRef the referenced
    ///        entity's persistent id, stringified (also a std::string), see
    ///        ScriptPropertyType
    using ValueType = std::variant<bool, int, float, std::string, glm::vec3>;

    std::string name;
    ScriptPropertyType type = ScriptPropertyType::Float;
    ValueType value;
};

/// @brief One of a behavior's [Serialized] fields, described independent of
///        any particular entity: the editor's property picker uses this to
///        know what to draw before any values are authored
/// @ingroup cpp_api
struct PropertyDescriptor {
    std::string name;
    ScriptPropertyType type;
};

/// @brief An entity with this component runs the named behavior each frame,
///        driven by ScriptSystem
/// @details `script` is resolved by the active IScriptBackend: the
///          NativeScriptBackend treats it as a BehaviorRegistry key (a C++
///          class registered with AELLO_NATIVE_BEHAVIOR); ManagedScriptBackend
///          treats it as a C# Script subclass name. `properties` authors
///          values for that script's [Serialized] fields; it isn't itself
///          reflected/registered the generic way (see
///          ScriptComponentRegistration.cpp for why and how its <Property>
///          children round-trip through World/Entity XML instead).
/// @ingroup entity_components
struct AELLO_REFLECT ScriptComponent : IComponent {
    std::string script;
    AELLO_IGNORE std::vector<ScriptProperty> properties;
};

} // namespace Aello::Script

#ifndef AELLO_METAGEN
#include <Aello_Script/Generated/ScriptComponent.reflect.hpp>
#endif
