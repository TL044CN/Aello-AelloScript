/**
 * @file ManagedScriptHandleComponent.hpp
 * @author Shodan
 * @brief Runtime-only mirror of an entity's live managed Script instance
 * @version 0.1
 * @date 2026-09-05
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <Aello/ECS/IComponent.hpp>

namespace Aello::Script {

/// @brief Runtime-only mirror of the live managed (C#) Script instance
///        currently attached to an entity, if any
/// @details Lets one script look up another entity's live script object via
///          Entity.GetScript<T>() on the C# side, the same idea as
///          GetComponent<T>() in other engines. Not a
///          ComponentRegistry-registered/reflected component; purely
///          internal bridge plumbing, emplaced by ManagedBehavior::onCreate()
///          and removed by ManagedBehavior::onDestroy(), never
///          authored/persisted.
/// @ingroup cpp_api
struct ManagedScriptHandleComponent : IComponent {
    /// @brief GCHandle::ToIntPtr() of the live C# Script instance, valid only
    ///        as long as this component exists
    void* handle = nullptr;
};

} // namespace Aello::Script
