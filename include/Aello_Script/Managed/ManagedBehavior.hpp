/**
 * @file ManagedBehavior.hpp
 * @author Shodan
 * @brief IScriptBehavior adapter over one managed (C#) Script instance
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_Script/IScriptBehavior.hpp"

#include <string>

namespace Aello::Script {

/// @brief Bridges the four IScriptBehavior hooks to a managed Script object
/// @details Holds an opaque managed handle (a GCHandle). The managed object is
///          created lazily in onCreate() (that hook has the registry + entity via
///          its ScriptContext); every subsequent hook marshals through
///          ManagedRuntime's entry points.
/// @ingroup cpp_api
class ManagedBehavior final : public IScriptBehavior {
private:
    std::string mManagedTypeName;
    void* mHandle = nullptr;

public:
    /// @param managedTypeName The C# type name (a Script subclass), validated by
    ///        ManagedScriptBackend before this is constructed
    explicit ManagedBehavior(std::string managedTypeName);
    ~ManagedBehavior() override;

private:
    void release();

public:
    void onCreate(ScriptContext& context) override;
    void onUpdate(ScriptContext& context, float deltaTime) override;
    void onCollision(ScriptContext& context, Entity other) override;
    void onDestroy(ScriptContext& context) override;
};

} // namespace Aello::Script
