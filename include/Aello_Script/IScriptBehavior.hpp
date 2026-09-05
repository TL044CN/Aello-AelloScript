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

/// @brief The behavior attached to a single entity via its ScriptComponent
/// @details One instance per (entity, ScriptComponent). ScriptSystem owns the
///          instance, calls onCreate() once before the first onUpdate(),
///          onUpdate() every frame the world is playing (before the physics
///          step), onCollision() after the step for each contact the entity is
///          in, and onDestroy() when the component/entity goes away or play
///          stops. Hooks are non-pure so a native behavior overrides only what
///          it needs; a managed adapter overrides all four.
/// @ingroup cpp_api
class IScriptBehavior {
protected:
    IScriptBehavior() = default;

public:
    virtual ~IScriptBehavior() = default;

    /// @brief Called once, before this behavior's first onUpdate()
    /// @param context The per-call binding surface
    virtual void onCreate(ScriptContext& context) {
        (void)context;
    }

    /// @brief Called every playing frame, before ScriptSystem's owner steps physics
    /// @param context The per-call binding surface
    /// @param deltaTime Seconds since the last update (already clamped by the caller)
    virtual void onUpdate(ScriptContext& context, float deltaTime) {
        (void)context;
        (void)deltaTime;
    }

    /// @brief Called after the physics step for each contact this entity is part of
    /// @param context The per-call binding surface
    /// @param other The other entity in the contact
    virtual void onCollision(ScriptContext& context, Entity other) {
        (void)context;
        (void)other;
    }

    /// @brief Called when the component or entity is removed, or play stops
    /// @param context The per-call binding surface
    virtual void onDestroy(ScriptContext& context) {
        (void)context;
    }
};

} // namespace Aello::Script
