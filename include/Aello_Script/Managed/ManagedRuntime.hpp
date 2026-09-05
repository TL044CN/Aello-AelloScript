/**
 * @file ManagedRuntime.hpp
 * @author Shodan
 * @brief Process-wide CoreCLR host. It starts hostfxr once and never shuts down.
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
/// @details A process-wide singleton. It is never torn down: hostfxr cannot
///          start again after it closes, so the runtime lives until process exit.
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

    /// @brief Starts the runtime if it is not already up
    /// @details Safe to call more than once.
    /// @throws Exceptions::AelloException if it cannot load the runtime,
    ///         hostfxr, or the SDK assembly
    void ensureStarted();

    /// @brief Whether ensureStarted() has succeeded
    /// @return True once the runtime is up
    bool started() const;

    /// @brief The resolved managed entry points, valid only after ensureStarted()
    /// @return The entry-point table
    const ManagedEntryPoints& entryPoints() const;
};

} // namespace Aello::Script
