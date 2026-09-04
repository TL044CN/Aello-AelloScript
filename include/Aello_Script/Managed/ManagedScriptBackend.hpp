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

#include <memory>
#include <string>
#include <vector>

namespace Aello::Script {

class IScriptAsset;
class IScriptBehavior;

/// @brief The CoreCLR script backend
/// @details Point it at a game assembly (an IScriptAsset built from the
///          project's .csproj) with setScriptAsset(), then load(). create()
///          returns a ManagedBehavior for any name that resolves to a Script
///          subclass in that assembly, nullptr otherwise (so a CompositeScriptBackend
///          can fall through to the native backend).
class ManagedScriptBackend final : public IScriptBackend {
private:
    std::shared_ptr<IScriptAsset> mScriptAsset;
    bool mAssemblyLoaded = false;

public:
    /// @brief Set the game script assembly to load on the next load()
    /// @param asset The script asset (its assemblyPath() is what gets loaded)
    void setScriptAsset(std::shared_ptr<IScriptAsset> asset);

    void load() override;
    void unload() override;

    std::unique_ptr<IScriptBehavior> create(const std::string& script) override;

    /// @brief The Script subclass names the loaded assembly exposes, for the
    ///        editor's ScriptComponent picker
    /// @return The names, empty if no assembly is loaded yet
    std::vector<std::string> behaviorNames() const;
};

} // namespace Aello::Script
