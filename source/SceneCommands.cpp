/**
 * @file SceneCommands.cpp
 * @author Shodan
 * @brief Implementation of SceneCommands
 * @version 0.2
 * @date 2026-09-05
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_Script/SceneCommands.hpp"

#include <algorithm>
#include <utility>

namespace Aello::Script {

SceneCommands& SceneCommands::instance() {
    static SceneCommands commands;
    return commands;
}

void SceneCommands::requestDestroy(Entity entity) {
    if (entity.isNull()) return;
    if (std::find(mDestroyRequests.begin(), mDestroyRequests.end(), entity) == mDestroyRequests.end())
        mDestroyRequests.push_back(entity);
}

void SceneCommands::requestTint(Entity entity, const glm::vec3& color) {
    if (entity.isNull()) return;
    for (TintRequest& request : mTintRequests) {
        if (request.entity == entity) {
            request.color = color;
            return;
        }
    }
    mTintRequests.push_back(TintRequest{entity, color});
}

void SceneCommands::requestMaterialFrame(Entity entity, int index) {
    if (entity.isNull()) return;
    for (MaterialFrameRequest& request : mMaterialFrameRequests) {
        if (request.entity == entity) {
            request.index = index;
            return;
        }
    }
    mMaterialFrameRequests.push_back(MaterialFrameRequest{entity, index});
}

std::vector<Entity> SceneCommands::takeDestroyRequests() {
    return std::exchange(mDestroyRequests, {});
}

std::vector<SceneCommands::TintRequest> SceneCommands::takeTintRequests() {
    return std::exchange(mTintRequests, {});
}

std::vector<SceneCommands::MaterialFrameRequest> SceneCommands::takeMaterialFrameRequests() {
    return std::exchange(mMaterialFrameRequests, {});
}

void SceneCommands::clear() {
    mDestroyRequests.clear();
    mTintRequests.clear();
    mMaterialFrameRequests.clear();
}

} // namespace Aello::Script
