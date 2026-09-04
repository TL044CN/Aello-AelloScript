/**
 * @file ManagedApi.hpp
 * @author Shodan
 * @brief The C++/C# ABI: the native functions C# calls, and the managed entry
 *        points C++ calls
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <cstdint>

namespace Aello {
struct Transform;
}

namespace Aello::Script {

/// @brief Pack an Aello::Entity into one 64-bit value for the ABI
/// @param index The entity index (low 32 bits)
/// @param generation The entity generation (high 32 bits)
/// @return The packed handle
constexpr uint64_t packEntity(uint32_t index, uint32_t generation) {
    return (static_cast<uint64_t>(generation) << 32) | index;
}

/// @brief The native functions handed to managed code once, at startup
/// @details Every pointer returned by getTransform()/getRigidBody() is valid only
///          for the duration of the managed hook call it was fetched in - a
///          Registry mutation can move component storage. The managed side must
///          re-fetch, never cache.
struct NativeApi {
    /// @brief The entity's Transform, or null
    Aello::Transform* (*getTransform)(void* registry, uint64_t entity);
    /// @brief The entity's Aello::Physics::RigidBody, or null (typed void* to
    ///        keep this header free of the physics dependency)
    void* (*getRigidBody)(void* registry, uint64_t entity);
    /// @brief 1 if held, 0 otherwise (int, not bool, for a stable managed ABI)
    int (*inputKeyHeld)(int key);
    int (*inputKeyPressed)(int key);
    int (*inputKeyReleased)(int key);
    void (*inputMousePosition)(float outXy[2]);
    /// @brief level: 0 trace, 1 debug, 2 info, 3 warning, 4 error, 5 critical
    void (*log)(int level, const char* utf8, int length);
};

/// @brief The managed entry points, all [UnmanagedCallersOnly] on the C# side,
///        resolved with UNMANAGEDCALLERSONLY_METHOD
struct ManagedEntryPoints {
    void (*initialize)(const NativeApi* api);
    /// @return the number of Script subclasses found, or -1 on failure
    int (*loadUserAssembly)(const char* utf8Path);
    /// @return 1 if a Script subclass of that name is known, 0 otherwise
    int (*isBehavior)(const char* utf8Name);
    /// @return The number of distinct behavior names the loaded assembly exposes
    int (*behaviorCount)();
    /// @brief Write behavior name `index`'s UTF-8 bytes into a caller-owned buffer
    /// @param index The behavior's index; valid range is `[0, behaviorCount())`
    /// @param outUtf8 The caller-owned buffer to fill
    /// @param outCapacity The buffer's size in bytes, including the null terminator
    /// @return 1 and fills outUtf8 (truncated, null terminated) if index is
    ///         valid, 0 otherwise
    int (*behaviorNameAt)(int index, char* outUtf8, int outCapacity);
    /// @return an opaque managed handle, or null if the name is unknown
    void* (*createBehavior)(const char* utf8Name, void* registry, uint64_t entity);
    void (*invokeCreate)(void* handle);
    void (*invokeUpdate)(void* handle, float deltaTime, float time);
    void (*invokeCollision)(void* handle, uint64_t other);
    void (*invokeDestroy)(void* handle);
    void (*releaseBehavior)(void* handle);
};

} // namespace Aello::Script
