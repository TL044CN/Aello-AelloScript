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
/// @details Point it at a game assembly (an IScriptAsset built from the
///          project's .csproj) with setScriptAsset(), which loads it right
///          away (not deferred to the next load() call) so behaviorNames()/
///          describeProperties() are available for the editor Inspector
///          immediately, without needing to enter Play first. create()
///          returns a ManagedBehavior for any name that resolves to a Script
///          subclass in that assembly, nullptr otherwise (so a CompositeScriptBackend
///          can fall through to the native backend).
/// @ingroup cpp_api
class ManagedScriptBackend final : public IScriptBackend {
private:
    std::shared_ptr<IScriptAsset> mScriptAsset;
    bool mAssemblyLoaded = false;

public:
    /// @brief Set the game script assembly and load it immediately
    /// @param asset The script asset (its assemblyPath() is what gets loaded)
    /// @throws Exceptions::AelloException if the CoreCLR host itself fails to
    ///         start (e.g. no .NET runtime installed); a build/compile
    ///         failure in `asset` itself is not thrown, just logged (see load())
    void setScriptAsset(std::shared_ptr<IScriptAsset> asset);

    void load() override;
    void unload() override;

    std::unique_ptr<IScriptBehavior> create(const std::string& script) override;

    /// @brief The Script subclass names the loaded assembly exposes, for the
    ///        editor's ScriptComponent picker
    /// @return The names, empty if no assembly is loaded yet
    std::vector<std::string> behaviorNames() const;

    /// @brief A behavior's [Serialized] fields, for the editor's per-script
    ///        property editor, independent of any particular entity
    /// @param behaviorName A name from behaviorNames()
    /// @return The descriptors, empty if no assembly is loaded yet or the name
    ///         is unknown
    std::vector<PropertyDescriptor> describeProperties(const std::string& behaviorName) const;
};

} // namespace Aello::Script
