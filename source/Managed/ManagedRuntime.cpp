/**
 * @file ManagedRuntime.cpp
 * @author Shodan
 * @brief Implementation of ManagedRuntime
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_Script/Managed/ManagedRuntime.hpp"

#include <Aello/Core/Exceptions.hpp>
#include <Aello/Core/Input.hpp>
#include <Aello/Core/Logger.hpp>
#include <Aello/ECS/Entity.hpp>
#include <Aello/ECS/Registry.hpp>
#include <Aello/ECS/Transform.hpp>

#include <Aello_Physics/Components/RigidBody.hpp>

#include <coreclr_delegates.h>
#include <hostfxr.h>
#include <nethost.h>

#include <dlfcn.h>

#include <cstdint>
#include <filesystem>
#include <string>

#ifndef AELLO_SCRIPT_MANAGED_DLL_DIR
#define AELLO_SCRIPT_MANAGED_DLL_DIR ""
#endif

namespace Aello::Script {

namespace {

constexpr const char* ceBridgeType = "Aello.Internal.Bridge, Aello.Scripting";

Entity unpackEntity(uint64_t packed) {
    return Entity{static_cast<uint32_t>(packed & 0xFFFFFFFFu), static_cast<uint32_t>(packed >> 32)};
}

// --- the native callbacks handed to managed code -------------------------------

Aello::Transform* nativeGetTransform(void* registry, uint64_t entity) {
    return static_cast<Registry*>(registry)->tryGet<Transform>(unpackEntity(entity));
}

void* nativeGetRigidBody(void* registry, uint64_t entity) {
    return static_cast<Registry*>(registry)->tryGet<Physics::RigidBody>(unpackEntity(entity));
}

int nativeKeyHeld(int key) {
    return Aello::Input::instance().keyHeld(key) ? 1 : 0;
}
int nativeKeyPressed(int key) {
    return Aello::Input::instance().keyPressed(key) ? 1 : 0;
}
int nativeKeyReleased(int key) {
    return Aello::Input::instance().keyReleased(key) ? 1 : 0;
}
void nativeMousePosition(float outXy[2]) {
    glm::vec2 position = Aello::Input::instance().mousePosition();
    outXy[0] = position.x;
    outXy[1] = position.y;
}

void nativeLog(int level, const char* utf8, int length) {
    LogLevel logLevel = LogLevel::Info;
    switch (level) {
    case 0:
        logLevel = LogLevel::Trace;
        break;
    case 1:
        logLevel = LogLevel::Debug;
        break;
    case 2:
        logLevel = LogLevel::Info;
        break;
    case 3:
        logLevel = LogLevel::Warning;
        break;
    case 4:
        logLevel = LogLevel::Error;
        break;
    case 5:
        logLevel = LogLevel::Critical;
        break;
    default:
        break;
    }
    Logger::log(logLevel, "Script", std::string_view(utf8, static_cast<size_t>(length)));
}

// --- hostfxr loading ----------------------------------------------------------

struct HostFxr {
    hostfxr_initialize_for_runtime_config_fn initForConfig = nullptr;
    hostfxr_get_runtime_delegate_fn getDelegate = nullptr;
    hostfxr_close_fn close = nullptr;
};

HostFxr loadHostFxr() {
    char buffer[4096];
    size_t size = sizeof(buffer);
    if (get_hostfxr_path(buffer, &size, nullptr) != 0) {
        throw Exceptions::AelloException("ManagedRuntime: get_hostfxr_path() failed - is the .NET runtime installed?");
    }

    void* lib = dlopen(buffer, RTLD_LAZY | RTLD_LOCAL);
    if (not lib) {
        throw Exceptions::AelloException(std::string("ManagedRuntime: dlopen(hostfxr) failed: ") + dlerror());
    }

    HostFxr host;
    host.initForConfig =
        reinterpret_cast<hostfxr_initialize_for_runtime_config_fn>(dlsym(lib, "hostfxr_initialize_for_runtime_config"));
    host.getDelegate = reinterpret_cast<hostfxr_get_runtime_delegate_fn>(dlsym(lib, "hostfxr_get_runtime_delegate"));
    host.close = reinterpret_cast<hostfxr_close_fn>(dlsym(lib, "hostfxr_close"));
    if (not host.initForConfig || not host.getDelegate || not host.close) {
        throw Exceptions::AelloException("ManagedRuntime: hostfxr is missing an expected export");
    }
    return host;
}

load_assembly_and_get_function_pointer_fn getLoadAssembly(const HostFxr& host, const std::string& runtimeConfigPath) {
    hostfxr_handle context = nullptr;
    int rc = host.initForConfig(runtimeConfigPath.c_str(), nullptr, &context);
    // 0 = Success, 1 = Success_HostAlreadyInitialized, 2 = Success_DifferentRuntimeProperties
    if (rc > 2 || context == nullptr) {
        if (context) host.close(context);
        throw Exceptions::AelloException("ManagedRuntime: hostfxr_initialize_for_runtime_config('" + runtimeConfigPath +
                                         "') failed, rc=" + std::to_string(rc));
    }

    void* delegate = nullptr;
    rc = host.getDelegate(context, hdt_load_assembly_and_get_function_pointer, &delegate);
    host.close(context);
    if (rc != 0 || delegate == nullptr) {
        throw Exceptions::AelloException("ManagedRuntime: hostfxr_get_runtime_delegate() failed, rc=" +
                                         std::to_string(rc));
    }
    return reinterpret_cast<load_assembly_and_get_function_pointer_fn>(delegate);
}

template<typename Fn>
Fn resolveEntryPoint(load_assembly_and_get_function_pointer_fn loadAssembly, const std::string& assemblyPath,
                     const char* method) {
    void* fn = nullptr;
    int rc = loadAssembly(assemblyPath.c_str(), ceBridgeType, method, UNMANAGEDCALLERSONLY_METHOD, nullptr, &fn);
    if (rc != 0 || fn == nullptr) {
        throw Exceptions::AelloException(std::string("ManagedRuntime: could not resolve Bridge.") + method +
                                         " (rc=" + std::to_string(rc) + ")");
    }
    return reinterpret_cast<Fn>(fn);
}

} // namespace

ManagedRuntime& ManagedRuntime::instance() {
    static ManagedRuntime runtime;
    return runtime;
}

void ManagedRuntime::ensureStarted() {
    if (mStarted) return;

    std::filesystem::path dllDir = AELLO_SCRIPT_MANAGED_DLL_DIR;
    std::filesystem::path sdkAssembly = dllDir / "Aello.Scripting.dll";
    std::filesystem::path runtimeConfig = dllDir / "Aello.Scripting.runtimeconfig.json";
    if (not std::filesystem::exists(sdkAssembly) || not std::filesystem::exists(runtimeConfig)) {
        throw Exceptions::AelloException("ManagedRuntime: Aello.Scripting.dll / .runtimeconfig.json not found in '" +
                                         dllDir.string() + "'");
    }

    HostFxr host = loadHostFxr();
    load_assembly_and_get_function_pointer_fn loadAssembly = getLoadAssembly(host, runtimeConfig.string());
    std::string assembly = sdkAssembly.string();

    mEntryPoints.initialize =
        resolveEntryPoint<decltype(mEntryPoints.initialize)>(loadAssembly, assembly, "Initialize");
    mEntryPoints.loadUserAssembly =
        resolveEntryPoint<decltype(mEntryPoints.loadUserAssembly)>(loadAssembly, assembly, "LoadUserAssembly");
    mEntryPoints.isBehavior =
        resolveEntryPoint<decltype(mEntryPoints.isBehavior)>(loadAssembly, assembly, "IsBehavior");
    mEntryPoints.behaviorCount =
        resolveEntryPoint<decltype(mEntryPoints.behaviorCount)>(loadAssembly, assembly, "BehaviorCount");
    mEntryPoints.behaviorNameAt =
        resolveEntryPoint<decltype(mEntryPoints.behaviorNameAt)>(loadAssembly, assembly, "BehaviorNameAt");
    mEntryPoints.createBehavior =
        resolveEntryPoint<decltype(mEntryPoints.createBehavior)>(loadAssembly, assembly, "CreateBehavior");
    mEntryPoints.invokeCreate =
        resolveEntryPoint<decltype(mEntryPoints.invokeCreate)>(loadAssembly, assembly, "InvokeCreate");
    mEntryPoints.invokeUpdate =
        resolveEntryPoint<decltype(mEntryPoints.invokeUpdate)>(loadAssembly, assembly, "InvokeUpdate");
    mEntryPoints.invokeCollision =
        resolveEntryPoint<decltype(mEntryPoints.invokeCollision)>(loadAssembly, assembly, "InvokeCollision");
    mEntryPoints.invokeDestroy =
        resolveEntryPoint<decltype(mEntryPoints.invokeDestroy)>(loadAssembly, assembly, "InvokeDestroy");
    mEntryPoints.releaseBehavior =
        resolveEntryPoint<decltype(mEntryPoints.releaseBehavior)>(loadAssembly, assembly, "ReleaseBehavior");

    mNativeApi.getTransform = &nativeGetTransform;
    mNativeApi.getRigidBody = &nativeGetRigidBody;
    mNativeApi.inputKeyHeld = &nativeKeyHeld;
    mNativeApi.inputKeyPressed = &nativeKeyPressed;
    mNativeApi.inputKeyReleased = &nativeKeyReleased;
    mNativeApi.inputMousePosition = &nativeMousePosition;
    mNativeApi.log = &nativeLog;
    mEntryPoints.initialize(&mNativeApi);

    mStarted = true;
    AELLO_LOG_INFO("ManagedRuntime", "CoreCLR runtime started ({})", sdkAssembly.string());
}

bool ManagedRuntime::started() const {
    return mStarted;
}

const ManagedEntryPoints& ManagedRuntime::entryPoints() const {
    return mEntryPoints;
}

} // namespace Aello::Script
