/**
 * @file SceneCommands.hpp
 * @author Shodan
 * @brief Deferred scene-mutation requests a script can raise, drained by the
 *        owner that holds the renderer (an editor viewport, a shipping layer)
 * @version 0.2
 * @date 2026-09-05
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <Aello/ECS/Entity.hpp>

#include <glm/vec3.hpp>

#include <vector>

namespace Aello::Script {

/// @brief The channel a running script uses to request scene changes that are
///        not safe to make inside a hook, such as destroying an entity
/// @details A process-wide singleton. A script pushes requests during its hooks.
///          The play-session owner drains them once per frame, after the script
///          and physics step.
/// @ingroup cpp_api
class SceneCommands {
public:
    /// @brief An entity and the color to retint its renderable
    struct TintRequest {
        Entity entity;
        glm::vec3 color;
    };

    /// @brief An entity and the atlas Line frame to show for its material
    struct MaterialFrameRequest {
        Entity entity;
        int index;
    };

    /// @brief The process-wide command channel
    /// @return The singleton
    static SceneCommands& instance();

    /// @brief Requests that `entity` is destroyed after the current frame's
    ///        script and physics work
    /// @details A no-op if `entity` is already queued this frame.
    /// @param entity The entity to destroy
    void requestDestroy(Entity entity);

    /// @brief Requests a retint of `entity`'s renderable (RSprite/RMesh)
    /// @details The last request for an entity this frame wins.
    /// @param entity The entity whose renderable to retint
    /// @param color Linear RGB multiplier (1,1,1 = untinted)
    void requestTint(Entity entity, const glm::vec3& color);

    /// @brief Requests that `entity`'s renderable shows frame `index` of the
    ///        atlas Line its material binds to AlbedoMap
    /// @details The last request for an entity this frame wins.
    /// @param entity The entity whose renderable to reframe
    /// @param index Zero-based frame index into the Line
    void requestMaterialFrame(Entity entity, int index);

    /// @brief Takes and clears the queued destroy requests
    std::vector<Entity> takeDestroyRequests();
    /// @brief Takes and clears the queued tint requests
    std::vector<TintRequest> takeTintRequests();
    /// @brief Takes and clears the queued material-frame requests
    std::vector<MaterialFrameRequest> takeMaterialFrameRequests();

    /// @brief Drops every queued request
    /// @details The owner calls this when a play session starts or stops.
    void clear();

private:
    SceneCommands() = default;

    std::vector<Entity> mDestroyRequests;
    std::vector<TintRequest> mTintRequests;
    std::vector<MaterialFrameRequest> mMaterialFrameRequests;
};

} // namespace Aello::Script
