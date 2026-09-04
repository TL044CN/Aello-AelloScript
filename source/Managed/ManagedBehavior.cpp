/**
 * @file ManagedBehavior.cpp
 * @author Shodan
 * @brief Implementation of ManagedBehavior
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_Script/Managed/ManagedBehavior.hpp"

#include "Aello_Script/Managed/ManagedApi.hpp"
#include "Aello_Script/Managed/ManagedRuntime.hpp"
#include "Aello_Script/Managed/ManagedScriptHandleComponent.hpp"
#include "Aello_Script/ScriptComponent.hpp"
#include "Aello_Script/ScriptContext.hpp"

#include <Aello/Core/Logger.hpp>
#include <Aello/ECS/EntityIdComponent.hpp>
#include <Aello/ECS/Registry.hpp>

#include <charconv>
#include <utility>

namespace Aello::Script {

namespace {

uint64_t pack(Entity entity) {
    return packEntity(entity.index, entity.generation);
}

const ManagedEntryPoints& entryPoints() {
    return ManagedRuntime::instance().entryPoints();
}

/// @brief Push one authored ScriptProperty onto a live managed instance,
///        resolving an EntityRef's authored (stringified) persistent id
///        against `registry` first; see ManagedBehavior::onCreate() for
///        when this runs
void applyProperty(void* handle, const ScriptProperty& property, Registry& registry) {
    const ManagedEntryPoints& api = entryPoints();
    int applied = 0;

    switch (property.type) {
    case ScriptPropertyType::Bool:
        applied = api.setPropertyBool(handle, property.name.c_str(), std::get<bool>(property.value) ? 1 : 0);
        break;
    case ScriptPropertyType::Int:
        applied = api.setPropertyInt(handle, property.name.c_str(), std::get<int>(property.value));
        break;
    case ScriptPropertyType::Float:
        applied = api.setPropertyFloat(handle, property.name.c_str(), std::get<float>(property.value));
        break;
    case ScriptPropertyType::String:
        applied = api.setPropertyString(handle, property.name.c_str(), std::get<std::string>(property.value).c_str());
        break;
    case ScriptPropertyType::Vector3: {
        const glm::vec3& vector = std::get<glm::vec3>(property.value);
        applied = api.setPropertyVector3(handle, property.name.c_str(), vector.x, vector.y, vector.z);
        break;
    }
    case ScriptPropertyType::EntityRef: {
        const std::string& rawId = std::get<std::string>(property.value);
        Id id = 0;
        std::from_chars(rawId.data(), rawId.data() + rawId.size(), id);
        Entity target = findEntityById(registry, id);
        applied = api.setPropertyEntity(handle, property.name.c_str(), pack(target));
        break;
    }
    }

    if (not applied) {
        AELLO_LOG_WARNING("ManagedBehavior", "Could not apply serialized property '{}'", property.name);
    }
}

} // namespace

ManagedBehavior::ManagedBehavior(std::string managedTypeName) : mManagedTypeName(std::move(managedTypeName)) {}

ManagedBehavior::~ManagedBehavior() {
    release();
}

void ManagedBehavior::release() {
    if (mHandle) {
        entryPoints().releaseBehavior(mHandle);
        mHandle = nullptr;
    }
}

void ManagedBehavior::onCreate(ScriptContext& context) {
    mHandle = entryPoints().createBehavior(mManagedTypeName.c_str(), &context.registry(), pack(context.entity()));
    if (not mHandle) return;

    context.registry().emplace<ManagedScriptHandleComponent>(context.entity(), mHandle);

    if (const ScriptComponent* component = context.registry().tryGet<ScriptComponent>(context.entity())) {
        for (const ScriptProperty& property : component->properties)
            applyProperty(mHandle, property, context.registry());
    }

    entryPoints().invokeCreate(mHandle);
}

void ManagedBehavior::onUpdate(ScriptContext& context, float deltaTime) {
    if (mHandle) entryPoints().invokeUpdate(mHandle, deltaTime, context.time());
}

void ManagedBehavior::onCollision(ScriptContext& /*context*/, Entity other) {
    if (mHandle) entryPoints().invokeCollision(mHandle, pack(other));
}

void ManagedBehavior::onDestroy(ScriptContext& context) {
    if (mHandle) {
        context.registry().remove<ManagedScriptHandleComponent>(context.entity());
        entryPoints().invokeDestroy(mHandle);
        release();
    }
}

} // namespace Aello::Script
