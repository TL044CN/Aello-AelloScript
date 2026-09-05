/**
 * @file IScriptBackend.hpp
 * @author Shodan
 * @brief Supplies IScriptBehavior instances by name - the seam a C# host slots into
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

/// @brief The pluggable half of the scripting system: turns a ScriptComponent's
///        `script` name into a behavior instance
/// @details v1 has one implementation, NativeScriptBackend (names resolve to C++
///          classes). A managed backend hosting CoreCLR can be added behind this
///          interface with no change to ScriptSystem, ScriptComponent or the
///          editor wiring.
/// @ingroup cpp_api
class IScriptBackend {
public:
    virtual ~IScriptBackend() = default;

    /// @brief Called once by ScriptSystem before the first create() of a play session
    virtual void load() {}

    /// @brief Re-acquire whatever backs the behaviors (v1 native: nothing to do;
    ///        a managed backend reloads its assembly here for hot-reload)
    virtual void reload() {}

    /// @brief Called by ScriptSystem::shutdown(), after every behavior's onDestroy()
    virtual void unload() {}

    /// @brief Create the behavior for a script name
    /// @param script The ScriptComponent::script value
    /// @return The behavior, or nullptr if the name is unknown
    virtual std::unique_ptr<IScriptBehavior> create(const std::string& script) = 0;
};

} // namespace Aello::Script
