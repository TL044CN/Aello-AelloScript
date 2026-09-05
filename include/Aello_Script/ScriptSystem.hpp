/**
 * @file ScriptSystem.hpp
 * @author Shodan
 * @brief Per-frame driver for every ScriptComponent entity in a registry
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <Aello/ECS/Entity.hpp>

#include <Aello_Physics/Contact.hpp>

#include <memory>
#include <span>
#include <string>
#include <unordered_map>

namespace Aello::ECS {
class Registry;
} // namespace Aello::ECS

namespace Aello {
using Registry = ECS::Registry;
class Input;
} // namespace Aello

namespace Aello::Script {

class IScriptBackend;
class IScriptBehavior;
class ScriptContext;

/// @brief Owns one IScriptBehavior per ScriptComponent entity and runs their
///        lifecycle each frame
/// @details This class borrows the registry, the backend, and the input. It is
///          non-movable. Construct it in place. Per frame, the owner calls
///          update() before it steps physics, then dispatchCollisions() with
///          that step's contacts. The owner calls shutdown() when play stops.
/// @ingroup entity_systems
class ScriptSystem {
private:
    struct Instance {
        std::unique_ptr<IScriptBehavior> behavior;
        std::string scriptName;
        bool created = false;
    };

    void sync();
    ScriptContext makeContext(Entity entity, float deltaTime);
    void destroyInstance(Entity entity, Instance& instance);

    Registry& mRegistry;
    IScriptBackend& mBackend;
    Input& mInput;
    std::unordered_map<Entity, Instance> mInstances;
    float mTotalTime = 0.0f;
    float mLastDeltaTime = 0.0f;
    bool mLoaded = false;

public:
    /// @param registry The scene registry to scan for ScriptComponent entities
    /// @param backend The backend that turns script names into behaviors
    /// @param input The polled input behaviors read through their ScriptContext
    ScriptSystem(Registry& registry, IScriptBackend& backend, Input& input);
    ~ScriptSystem();

    ScriptSystem(const ScriptSystem&) = delete;
    ScriptSystem& operator=(const ScriptSystem&) = delete;
    ScriptSystem(ScriptSystem&&) = delete;
    ScriptSystem& operator=(ScriptSystem&&) = delete;

    /// @brief Instantiates a behavior for every current ScriptComponent entity
    ///        and calls onCreate()
    /// @details Safe to call more than once.
    void onWorldLoaded();

    /// @brief Re-syncs instances against the registry, then calls onUpdate() on each
    /// @param deltaTime Seconds since the last update. The caller should clamp it.
    void update(float deltaTime);

    /// @brief Calls onCollision() for every behavior whose entity is in a contact
    /// @param contacts This frame's contacts from PhysicsWorld::getContacts()
    void dispatchCollisions(std::span<const Physics::Contact> contacts);

    /// @brief Calls onDestroy() on every live behavior and drops them all
    void shutdown();
};

} // namespace Aello::Script
