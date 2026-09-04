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
#include "Aello_Script/ScriptContext.hpp"

#include <Aello/ECS/Registry.hpp>

#include <utility>

namespace Aello::Script {

namespace {

uint64_t pack(Entity entity) {
    return packEntity(entity.index, entity.generation);
}

const ManagedEntryPoints& entryPoints() {
    return ManagedRuntime::instance().entryPoints();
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
    if (mHandle) entryPoints().invokeCreate(mHandle);
}

void ManagedBehavior::onUpdate(ScriptContext& context, float deltaTime) {
    if (mHandle) entryPoints().invokeUpdate(mHandle, deltaTime, context.time());
}

void ManagedBehavior::onCollision(ScriptContext& /*context*/, Entity other) {
    if (mHandle) entryPoints().invokeCollision(mHandle, pack(other));
}

void ManagedBehavior::onDestroy(ScriptContext& /*context*/) {
    if (mHandle) {
        entryPoints().invokeDestroy(mHandle);
        release();
    }
}

} // namespace Aello::Script
