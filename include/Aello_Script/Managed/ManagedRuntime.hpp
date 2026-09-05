/**
 * @file ManagedRuntime.hpp
 * @author Shodan
 * @brief Process-wide CoreCLR host - boots hostfxr once, resolves the managed
 *        entry points, and never shuts down
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_Script/Managed/ManagedApi.hpp"

#include <string>

namespace Aello::Script {

/// @brief The one CoreCLR runtime for this process
/// @details A Meyer's singleton. ensureStarted() loads hostfxr (via nethost),
///          initialises the runtime against Aello.Scripting's runtimeconfig.json,
///          loads Aello.Scripting.dll, resolves every ManagedEntryPoints function
///          and calls initialize() with the native callback table. It is never
///          torn down - one CoreCLR per process, and hostfxr cannot be
///          re-initialised after close; the OS reclaims it at process exit. This
///          sidesteps every static-destruction-order hazard.
/// @ingroup cpp_api
class ManagedRuntime {
private:
    bool mStarted = false;
    ManagedEntryPoints mEntryPoints{};
    NativeApi mNativeApi{};

    ManagedRuntime() = default;

public:
    /// @brief The process-wide runtime
    /// @return The singleton
    static ManagedRuntime& instance();

    /// @brief Boot the runtime if it isn't already up - safe to call repeatedly
    /// @throws Exceptions::AelloException if the runtime, hostfxr or the SDK
    ///         assembly can't be loaded
    void ensureStarted();

    /// @brief Whether ensureStarted() has succeeded
    /// @return True once the runtime is up
    bool started() const;

    /// @brief The resolved managed entry points - only valid after ensureStarted()
    /// @return The entry-point table
    const ManagedEntryPoints& entryPoints() const;
};

} // namespace Aello::Script
