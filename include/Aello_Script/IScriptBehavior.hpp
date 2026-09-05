/**
 * @file IScriptBehavior.hpp
 * @author Shodan
 * @brief One entity's script behavior - the lifecycle hooks ScriptSystem calls
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <Aello/ECS/Entity.hpp>

namespace Aello::Script {

class ScriptContext;

/// @brief The behavior attached to one entity through its ScriptComponent
/// @details ScriptSystem owns one instance per entity and calls the hooks in
///          this order:
///          - onCreate() once, before the first onUpdate()
///          - onUpdate() every playing frame, before the physics step
///          - onCollision() after the step, once per contact the entity is in
///          - onDestroy() when the component or entity is removed, or play stops
///          Each hook has a default no-op body.
/// @ingroup cpp_api
class IScriptBehavior {
protected:
    IScriptBehavior() = default;

public:
    virtual ~IScriptBehavior() = default;

    /// @brief Runs once, before this behavior's first onUpdate()
    /// @param context The per-call binding surface
    virtual void onCreate(ScriptContext& context) {
        (void)context;
    }

    /// @brief Runs every playing frame, before the physics step
    /// @param context The per-call binding surface
    /// @param deltaTime Seconds since the last update. The caller clamps it.
    virtual void onUpdate(ScriptContext& context, float deltaTime) {
        (void)context;
        (void)deltaTime;
    }

    /// @brief Runs after the physics step, once per contact this entity is in
    /// @param context The per-call binding surface
    /// @param other The other entity in the contact
    virtual void onCollision(ScriptContext& context, Entity other) {
        (void)context;
        (void)other;
    }

    /// @brief Runs when the component or entity is removed, or play stops
    /// @param context The per-call binding surface
    virtual void onDestroy(ScriptContext& context) {
        (void)context;
    }
};

} // namespace Aello::Script
