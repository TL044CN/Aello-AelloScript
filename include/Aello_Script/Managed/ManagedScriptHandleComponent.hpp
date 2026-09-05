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

/// @brief Runtime-only mirror of the live managed (C#) Script instance on an
///        entity, if any
/// @details Lets a C# script reach another entity's script object through
///          Entity.GetScript<T>(). ManagedBehavior::onCreate() adds it and
///          ManagedBehavior::onDestroy() removes it. Never authored or persisted.
/// @ingroup cpp_api
struct ManagedScriptHandleComponent : IComponent {
    /// @brief GCHandle::ToIntPtr() of the live C# Script instance, valid only
    ///        as long as this component exists
    void* handle = nullptr;
};

} // namespace Aello::Script
