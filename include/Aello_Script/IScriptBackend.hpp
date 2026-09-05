/**
 * @file IScriptBackend.hpp
 * @author Shodan
 * @brief Supplies IScriptBehavior instances by name. A C# host can replace it.
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <memory>
#include <string>

namespace Aello::Script {

class IScriptBehavior;

/// @brief Turns a ScriptComponent script name into an IScriptBehavior instance
/// @details NativeScriptBackend resolves a name to a C++ class.
///          ManagedScriptBackend resolves a name to a C# class in a CoreCLR host.
/// @ingroup cpp_api
class IScriptBackend {
public:
    virtual ~IScriptBackend() = default;

    /// @brief ScriptSystem calls this once before the first create() of a play session
    virtual void load() {}

    /// @brief Re-reads the behavior source for a hot-reload
    /// @details NativeScriptBackend does nothing. ManagedScriptBackend reloads its assembly.
    virtual void reload() {}

    /// @brief ScriptSystem::shutdown() calls this after every onDestroy()
    virtual void unload() {}

    /// @brief Creates the behavior for a script name
    /// @param script The ScriptComponent::script value
    /// @return The behavior, or nullptr if the name is unknown
    virtual std::unique_ptr<IScriptBehavior> create(const std::string& script) = 0;
};

} // namespace Aello::Script
