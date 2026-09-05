/**
 * @file ManagedScriptBackend.hpp
 * @author Shodan
 * @brief IScriptBackend that resolves script names to C# Script subclasses
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_Script/IScriptBackend.hpp"
#include "Aello_Script/ScriptComponent.hpp"

#include <memory>
#include <string>
#include <vector>

namespace Aello::Script {

class IScriptAsset;
class IScriptBehavior;

/// @brief The CoreCLR script backend
/// @details Call setScriptAsset() with a game assembly. It loads the assembly at
///          once, so behaviorNames() and describeProperties() work before Play.
///          create() returns a ManagedBehavior for a name that resolves to a
///          Script subclass in that assembly, or nullptr otherwise.
/// @ingroup cpp_api
class ManagedScriptBackend final : public IScriptBackend {
private:
    std::shared_ptr<IScriptAsset> mScriptAsset;
    bool mAssemblyLoaded = false;

public:
    /// @brief Sets the game script assembly and loads it at once
    /// @param asset The script asset. Its assemblyPath() is loaded.
    /// @throws Exceptions::AelloException if the CoreCLR host fails to start. A
    ///         build failure in `asset` is logged, not thrown.
    void setScriptAsset(std::shared_ptr<IScriptAsset> asset);

    void load() override;
    void unload() override;

    std::unique_ptr<IScriptBehavior> create(const std::string& script) override;

    /// @brief The Script subclass names the loaded assembly exposes, for the
    ///        editor's ScriptComponent picker
    /// @return The names, empty if no assembly is loaded yet
    std::vector<std::string> behaviorNames() const;

    /// @brief A behavior's [Parameter] fields, for the editor's per-script
    ///        property editor, independent of any particular entity
    /// @param behaviorName A name from behaviorNames()
    /// @return The descriptors, empty if no assembly is loaded yet or the name
    ///         is unknown
    std::vector<PropertyDescriptor> describeProperties(const std::string& behaviorName) const;
};

} // namespace Aello::Script
