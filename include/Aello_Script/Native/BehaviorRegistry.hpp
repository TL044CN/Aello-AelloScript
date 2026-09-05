/**
 * @file BehaviorRegistry.hpp
 * @author Shodan
 * @brief Process-wide name -> C++ behavior factory table for NativeScriptBackend
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace Aello::Script {

class IScriptBehavior;

/// @brief Maps a script name to a factory for a native C++ behavior
/// @details A Meyer's singleton, same SIOF-safe pattern as
///          Aello::EntityRuntimeBuilderRegistry / Aello::ComponentRegistry -
///          behaviors register from static initializers (see
///          AELLO_NATIVE_BEHAVIOR), in any link order. A behavior compiled into a
///          shared library only appears once that library's static initializers
///          have run.
/// @ingroup cpp_api
class BehaviorRegistry {
public:
    /// @brief A non-capturing factory producing one fresh behavior instance
    using Factory = std::unique_ptr<IScriptBehavior> (*)();

private:
    std::vector<std::pair<std::string, Factory>> mFactories;

public:
    /// @brief The process-wide registry
    /// @return The singleton
    static BehaviorRegistry& instance();

    /// @brief Register a factory under a name (last registration for a name wins)
    /// @param name The script name, as it appears in a ScriptComponent
    /// @param factory The factory for that behavior
    void add(std::string name, Factory factory);

    /// @brief Look up a factory
    /// @param name The script name
    /// @return The factory, or nullptr if the name is not registered
    Factory find(const std::string& name) const;

    /// @brief Every registered name, in registration order - for editor pickers
    /// @return The names
    std::vector<std::string> names() const;
};

} // namespace Aello::Script
