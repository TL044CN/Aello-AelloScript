/**
 * @file ScriptSystem.cpp
 * @author Shodan
 * @brief Implementation of ScriptSystem
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_Script/ScriptSystem.hpp"

#include "Aello_Script/IScriptBackend.hpp"
#include "Aello_Script/IScriptBehavior.hpp"
#include "Aello_Script/ScriptComponent.hpp"
#include "Aello_Script/ScriptContext.hpp"

#include <Aello/Core/Logger.hpp>
#include <Aello/ECS/Registry.hpp>

#include <vector>

namespace Aello::Script {

ScriptSystem::ScriptSystem(Registry& registry, IScriptBackend& backend, Input& input)
    : mRegistry(registry), mBackend(backend), mInput(input) {}

ScriptSystem::~ScriptSystem() {
    shutdown();
}

ScriptContext ScriptSystem::makeContext(Entity entity, float deltaTime) {
    return ScriptContext(mRegistry, mInput, entity, deltaTime, mTotalTime);
}

void ScriptSystem::destroyInstance(Entity entity, Instance& instance) {
    if (instance.created && instance.behavior) {
        ScriptContext context = makeContext(entity, mLastDeltaTime);
        instance.behavior->onDestroy(context);
    }
    instance.created = false;
}

void ScriptSystem::sync() {
    if (not mLoaded) {
        mBackend.load();
        mLoaded = true;
    }

    std::vector<Entity> seen;
    mRegistry.each<ScriptComponent>([&](Entity entity, ScriptComponent& component) {
        seen.push_back(entity);

        auto it = mInstances.find(entity);
        if (it == mInstances.end()) {
            Instance instance;
            instance.scriptName = component.script;
            instance.behavior = mBackend.create(component.script);
            if (not instance.behavior) {
                AELLO_LOG_WARNING("ScriptSystem", "No behavior registered for script '{}' (entity {})",
                                  component.script, entity.index);
            }
            it = mInstances.emplace(entity, std::move(instance)).first;
        } else if (it->second.scriptName != component.script) {
            destroyInstance(entity, it->second);
            it->second.scriptName = component.script;
            it->second.behavior = mBackend.create(component.script);
            if (not it->second.behavior) {
                AELLO_LOG_WARNING("ScriptSystem", "No behavior registered for script '{}' (entity {})",
                                  component.script, entity.index);
            }
        }

        Instance& instance = it->second;
        if (instance.behavior && not instance.created) {
            ScriptContext context = makeContext(entity, mLastDeltaTime);
            instance.behavior->onCreate(context);
            instance.created = true;
        }
    });

    for (auto it = mInstances.begin(); it != mInstances.end();) {
        bool stillPresent = false;
        for (Entity entity : seen) {
            if (entity == it->first) {
                stillPresent = true;
                break;
            }
        }
        if (stillPresent) {
            ++it;
            continue;
        }
        destroyInstance(it->first, it->second);
        it = mInstances.erase(it);
    }
}

void ScriptSystem::onWorldLoaded() {
    sync();
}

void ScriptSystem::update(float deltaTime) {
    mLastDeltaTime = deltaTime;
    mTotalTime += deltaTime;
    sync();

    std::vector<Entity> entities;
    entities.reserve(mInstances.size());
    for (const auto& [entity, instance] : mInstances)
        entities.push_back(entity);

    for (Entity entity : entities) {
        auto it = mInstances.find(entity);
        if (it == mInstances.end()) continue;
        Instance& instance = it->second;
        if (not instance.behavior || not instance.created) continue;
        ScriptContext context = makeContext(entity, deltaTime);
        instance.behavior->onUpdate(context, deltaTime);
    }
}

void ScriptSystem::dispatchCollisions(std::span<const Physics::Contact> contacts) {
    for (const Physics::Contact& contact : contacts) {
        for (auto [self, other] : {std::pair{contact.a, contact.b}, std::pair{contact.b, contact.a}}) {
            auto it = mInstances.find(self);
            if (it == mInstances.end()) continue;
            Instance& instance = it->second;
            if (not instance.behavior || not instance.created) continue;
            ScriptContext context = makeContext(self, mLastDeltaTime);
            instance.behavior->onCollision(context, other);
        }
    }
}

void ScriptSystem::shutdown() {
    for (auto& [entity, instance] : mInstances)
        destroyInstance(entity, instance);
    mInstances.clear();
    if (mLoaded) {
        mBackend.unload();
        mLoaded = false;
    }
    mTotalTime = 0.0f;
    mLastDeltaTime = 0.0f;
}

} // namespace Aello::Script
