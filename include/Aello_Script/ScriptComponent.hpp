/**
 * @file ScriptComponent.hpp
 * @author Shodan
 * @brief ECS component naming the behavior an entity runs
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <Aello/ECS/IComponent.hpp>
#include <Aello/ECS/Reflect.hpp>
#include <Aello/ECS/ReflectMarkers.hpp>

#include <string>

namespace Aello::Script {

/// @brief An entity with this component runs the named behavior each frame,
///        driven by ScriptSystem
/// @details `script` is resolved by the active IScriptBackend: the
///          NativeScriptBackend treats it as a BehaviorRegistry key (a C++ class
///          registered with AELLO_NATIVE_BEHAVIOR); a future managed backend
///          treats it as a C# script id, behind the same interface.
struct AELLO_COMPONENT("Script") ScriptComponent : IComponent {
    std::string script;
};

} // namespace Aello::Script

#ifndef AELLO_METAGEN
#include <Aello_Script/Generated/ScriptComponent.reflect.hpp>
#endif
