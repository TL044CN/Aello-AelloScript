/**
 * @file ScriptContext.hpp
 * @author Shodan
 * @brief The binding surface handed to an IScriptBehavior on every hook call
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <Aello/Core/Logger.hpp>
#include <Aello/ECS/Entity.hpp>

#include <glm/vec3.hpp>

#include <string_view>

namespace Aello::ECS {
class Registry;
struct Transform;
} // namespace Aello::ECS

namespace Aello {
using Registry = ECS::Registry;
using Transform = ECS::Transform;
class Input;
class Audio;
} // namespace Aello

namespace Aello::Physics {
struct RigidBody;
} // namespace Aello::Physics

namespace Aello::Script {

/// @brief What a behavior can reach from inside its hooks
/// @details ScriptSystem builds a fresh one on the stack for each hook call. It
///          holds only references. transform() and rigidBody() act on the
///          behavior's own entity.
/// @ingroup cpp_api
class ScriptContext {
private:
    Registry& mRegistry;
    Input& mInput;
    Entity mEntity;
    float mDeltaTime;
    float mTime;

public:
    /// @param registry The scene registry
    /// @param input The process-wide polled input
    /// @param entity The entity this behavior is attached to
    /// @param deltaTime Seconds since the last update
    /// @param time Total seconds the script system has been running this session
    ScriptContext(Registry& registry, Input& input, Entity entity, float deltaTime, float time);

    /// @brief The entity this behavior is attached to
    /// @return The entity
    Entity entity() const;

    /// @brief The scene registry, for cross-entity access
    /// @return The registry
    Registry& registry() const;

    /// @brief The polled keyboard/mouse state
    /// @return The Input singleton
    Input& input() const;

    /// @brief The audio facade, for playing sound clips by AssetId/path
    /// @return The Audio singleton
    Audio& audio() const;

    /// @brief Requests that an entity is destroyed after this frame's script
    ///        and physics work
    /// @param entity The entity to destroy
    void destroy(Entity entity) const;

    /// @brief Requests that this behavior's own entity is destroyed
    void destroySelf() const;

    /// @brief Queues a retint of an entity's renderable (RSprite/RMesh)
    /// @details Drained after the physics step.
    /// @param entity The entity whose renderable to retint
    /// @param color Linear RGB multiplier (1,1,1 = untinted)
    void setTint(Entity entity, const glm::vec3& color) const;

    /// @brief Queues a switch of an entity's renderable to frame `index` of the
    ///        atlas Line its material binds to AlbedoMap
    /// @details Drained after the physics step.
    /// @param entity The entity whose renderable to reframe
    /// @param index Zero-based frame index into the Line
    void setMaterialFrame(Entity entity, int index) const;

    /// @brief Seconds since the last update
    /// @return The delta time
    float deltaTime() const;

    /// @brief Total seconds this script system has run this play session
    /// @return The elapsed time
    float time() const;

    /// @brief Write a line to the engine log under the "Script" category
    /// @param message The text
    /// @param level The severity
    void log(std::string_view message, LogLevel level = LogLevel::Info) const;

    /// @brief The entity's Transform, or nullptr if it has none
    /// @return A pointer to the Transform, or nullptr
    Transform* tryTransform() const;

    /// @brief The entity's Transform
    /// @return A reference to the Transform
    /// @throws Exceptions::AelloException if the entity has no Transform
    Transform& transform() const;

    /// @brief The entity's RigidBody, or nullptr if it has none
    /// @return A pointer to the RigidBody, or nullptr
    Physics::RigidBody* tryRigidBody() const;

    /// @brief The entity's RigidBody
    /// @return A reference to the RigidBody
    /// @throws Exceptions::AelloException if the entity has no RigidBody
    Physics::RigidBody& rigidBody() const;
};

} // namespace Aello::Script
