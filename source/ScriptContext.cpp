/**
 * @file ScriptContext.cpp
 * @author Shodan
 * @brief Implementation of ScriptContext
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_Script/ScriptContext.hpp"

#include "Aello_Script/SceneCommands.hpp"

#include <Aello/Core/Audio.hpp>
#include <Aello/Core/Exceptions.hpp>
#include <Aello/ECS/Registry.hpp>
#include <Aello/ECS/Transform.hpp>

#include <Aello_Physics/Components/RigidBody.hpp>

namespace Aello::Script {

ScriptContext::ScriptContext(Registry& registry, Input& input, Entity entity, float deltaTime, float time)
    : mRegistry(registry), mInput(input), mEntity(entity), mDeltaTime(deltaTime), mTime(time) {}

Entity ScriptContext::entity() const {
    return mEntity;
}

Registry& ScriptContext::registry() const {
    return mRegistry;
}

Input& ScriptContext::input() const {
    return mInput;
}

Audio& ScriptContext::audio() const {
    return Aello::Audio::instance();
}

void ScriptContext::destroy(Entity entity) const {
    SceneCommands::instance().requestDestroy(entity);
}

void ScriptContext::destroySelf() const {
    SceneCommands::instance().requestDestroy(mEntity);
}

void ScriptContext::setTint(Entity entity, const glm::vec3& color) const {
    SceneCommands::instance().requestTint(entity, color);
}

void ScriptContext::setMaterialFrame(Entity entity, int index) const {
    SceneCommands::instance().requestMaterialFrame(entity, index);
}

float ScriptContext::deltaTime() const {
    return mDeltaTime;
}

float ScriptContext::time() const {
    return mTime;
}

void ScriptContext::log(std::string_view message, LogLevel level) const {
    Logger::log(level, "Script", message);
}

Transform* ScriptContext::tryTransform() const {
    return mRegistry.tryGet<Transform>(mEntity);
}

Transform& ScriptContext::transform() const {
    Transform* transform = tryTransform();
    if (not transform) throw Exceptions::AelloException("ScriptContext::transform(): entity has no Transform");
    return *transform;
}

Physics::RigidBody* ScriptContext::tryRigidBody() const {
    return mRegistry.tryGet<Physics::RigidBody>(mEntity);
}

Physics::RigidBody& ScriptContext::rigidBody() const {
    Physics::RigidBody* body = tryRigidBody();
    if (not body) throw Exceptions::AelloException("ScriptContext::rigidBody(): entity has no RigidBody");
    return *body;
}

} // namespace Aello::Script
