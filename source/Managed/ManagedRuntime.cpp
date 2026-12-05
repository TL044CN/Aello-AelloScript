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

#include "Aello_Script/Managed/ManagedScriptHandleComponent.hpp"
#include "Aello_Script/SceneCommands.hpp"

#include <Aello/Core/Audio.hpp>
#include <Aello/Core/Exceptions.hpp>
#include <Aello/Core/Input.hpp>
#include <Aello/Core/Logger.hpp>
#include <Aello/ECS/Entity.hpp>
#include <Aello/ECS/EntityIdComponent.hpp>
#include <Aello/ECS/NameComponent.hpp>
#include <Aello/ECS/Registry.hpp>
#include <Aello/ECS/TagComponent.hpp>
#include <Aello/ECS/Transform.hpp>
#include <Aello/Serialization/ComponentRegistry.hpp>

#include <Aello_Physics/Components/RigidBody.hpp>

#include <coreclr_delegates.h>
#include <hostfxr.h>
#include <nethost.h>

#include <dlfcn.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#ifndef AELLO_SCRIPT_MANAGED_DLL_DIR
#define AELLO_SCRIPT_MANAGED_DLL_DIR ""
#endif

namespace Aello::Script {

namespace {

constexpr const char* ceBridgeType = "Aello.Internal.Bridge, Aello.Scripting";

Entity unpackEntity(uint64_t packed) {
    return Entity{static_cast<uint32_t>(packed & 0xFFFFFFFFu), static_cast<uint32_t>(packed >> 32)};
}

/// @brief The packed value for an invalid entity
/// @note Every native entry point below can get the id of a destroyed Registry,
///       or 0 from an unset C# Entity, so each one resolves the id first.
uint64_t invalidPacked() {
    return packEntity(Entity::ceInvalidIndex, 0);
}

Aello::Transform* nativeGetTransform(uint64_t world, uint64_t entity) {
    Registry* registry = Registry::find(world);
    if (not registry) return nullptr;
    return registry->tryGet<Transform>(unpackEntity(entity));
}

void* nativeGetRigidBody(uint64_t world, uint64_t entity) {
    Registry* registry = Registry::find(world);
    if (not registry) return nullptr;
    return registry->tryGet<Physics::RigidBody>(unpackEntity(entity));
}

void* nativeGetEntity(uint64_t world, uint64_t entity) {
    Registry* registry = Registry::find(world);
    if (not registry) return nullptr;
    return registry->isValid(unpackEntity(entity)) ? registry : nullptr;
}

void* nativeGetScriptHandle(uint64_t world, uint64_t entity) {
    Registry* registry = Registry::find(world);
    if (not registry) return nullptr;
    const ManagedScriptHandleComponent* component =
        registry->tryGet<ManagedScriptHandleComponent>(unpackEntity(entity));
    return component ? component->handle : nullptr;
}

uint64_t nativeFindEntityByName(uint64_t world, const char* utf8Name, int nameLength) {
    Registry* registry = Registry::find(world);
    if (not registry) return invalidPacked();
    Entity found = findEntityByName(*registry, std::string_view(utf8Name, static_cast<std::size_t>(nameLength)));
    return packEntity(found.index, found.generation);
}

uint64_t nativeFindEntityById(uint64_t world, uint64_t id) {
    Registry* registry = Registry::find(world);
    if (not registry) return invalidPacked();
    Entity found = findEntityById(*registry, id);
    return packEntity(found.index, found.generation);
}

uint64_t nativeGetEntityId(uint64_t world, uint64_t entity) {
    Registry* registry = Registry::find(world);
    if (not registry) return 0;
    const EntityIdComponent* idComponent = registry->tryGet<EntityIdComponent>(unpackEntity(entity));
    return idComponent ? idComponent->id : 0;
}

int nativeFindEntitiesByTag(uint64_t world, const char* utf8Tag, int tagLength, uint64_t* outHandles, int outCapacity) {
    Registry* registry = Registry::find(world);
    if (not registry) return 0;
    std::vector<Entity> found =
        findEntitiesByTag(*registry, std::string_view(utf8Tag, static_cast<std::size_t>(tagLength)));
    int written = std::min(static_cast<int>(found.size()), outCapacity);
    for (int i = 0; i < written; ++i)
        outHandles[i] =
            packEntity(found[static_cast<std::size_t>(i)].index, found[static_cast<std::size_t>(i)].generation);
    return static_cast<int>(found.size());
}

void* nativeGetComponentByTag(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength) {
    Registry* registry = Registry::find(world);
    if (not registry) return nullptr;
    const ComponentRegistryEntry* entry =
        ComponentRegistry::instance().find(std::string_view(utf8Tag, static_cast<std::size_t>(tagLength)));
    if (not entry || not entry->tryGetLiveErased) return nullptr;
    return entry->tryGetLiveErased(*registry, unpackEntity(entity));
}

/// @brief Finds `field` among `entry`'s reflected fields, restricted to `kind`
const ErasedField* findErasedField(const ComponentRegistryEntry& entry, std::string_view field,
                                   ErasedField::Kind kind) {
    for (const ErasedField& candidate : entry.fields) {
        if (candidate.kind == kind && candidate.name == field) return &candidate;
    }
    return nullptr;
}

/// @brief Resolves `entity`'s live `utf8Tag` component, then finds its
///        reflected `utf8Field` field of `kind`
/// @return A pointer to the field's live storage in the component, or null if
///         the registry, tag, entity, field, or kind does not resolve
std::byte* resolveComponentField(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength,
                                 const char* utf8Field, int fieldLength, ErasedField::Kind kind) {
    Registry* registry = Registry::find(world);
    if (not registry) return nullptr;
    const ComponentRegistryEntry* entry =
        ComponentRegistry::instance().find(std::string_view(utf8Tag, static_cast<std::size_t>(tagLength)));
    if (not entry || not entry->tryGetLiveErased) return nullptr;
    void* component = entry->tryGetLiveErased(*registry, unpackEntity(entity));
    if (not component) return nullptr;
    const ErasedField* field =
        findErasedField(*entry, std::string_view(utf8Field, static_cast<std::size_t>(fieldLength)), kind);
    if (not field) return nullptr;
    return static_cast<std::byte*>(component) + field->offset;
}

int nativeGetComponentFloatField(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength,
                                 const char* utf8Field, int fieldLength, float* outValue) {
    std::byte* field =
        resolveComponentField(world, entity, utf8Tag, tagLength, utf8Field, fieldLength, ErasedField::Kind::Float);
    if (not field) return 0;
    *outValue = *reinterpret_cast<float*>(field);
    return 1;
}

int nativeSetComponentFloatField(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength,
                                 const char* utf8Field, int fieldLength, float value) {
    std::byte* field =
        resolveComponentField(world, entity, utf8Tag, tagLength, utf8Field, fieldLength, ErasedField::Kind::Float);
    if (not field) return 0;
    *reinterpret_cast<float*>(field) = value;
    return 1;
}

int nativeGetComponentStringField(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength,
                                  const char* utf8Field, int fieldLength, char* outUtf8, int outCapacity) {
    std::byte* field =
        resolveComponentField(world, entity, utf8Tag, tagLength, utf8Field, fieldLength, ErasedField::Kind::String);
    if (not field) return 0;
    const auto& value = *reinterpret_cast<std::string*>(field);
    std::size_t copyLength = std::min(value.size(), static_cast<std::size_t>(outCapacity - 1));
    std::memcpy(outUtf8, value.data(), copyLength);
    outUtf8[copyLength] = '\0';
    return 1;
}

int nativeSetComponentStringField(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength,
                                  const char* utf8Field, int fieldLength, const char* utf8Value, int valueLength) {
    std::byte* field =
        resolveComponentField(world, entity, utf8Tag, tagLength, utf8Field, fieldLength, ErasedField::Kind::String);
    if (not field) return 0;
    *reinterpret_cast<std::string*>(field) = std::string(utf8Value, static_cast<std::size_t>(valueLength));
    return 1;
}

int nativeGetComponentVector3Field(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength,
                                   const char* utf8Field, int fieldLength, float* outX, float* outY, float* outZ) {
    std::byte* field =
        resolveComponentField(world, entity, utf8Tag, tagLength, utf8Field, fieldLength, ErasedField::Kind::Vec3);
    if (not field) return 0;
    const glm::vec3& value = *reinterpret_cast<glm::vec3*>(field);
    *outX = value.x;
    *outY = value.y;
    *outZ = value.z;
    return 1;
}

int nativeSetComponentVector3Field(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength,
                                   const char* utf8Field, int fieldLength, float x, float y, float z) {
    std::byte* field =
        resolveComponentField(world, entity, utf8Tag, tagLength, utf8Field, fieldLength, ErasedField::Kind::Vec3);
    if (not field) return 0;
    *reinterpret_cast<glm::vec3*>(field) = glm::vec3(x, y, z);
    return 1;
}

int nativeGetComponentQuatField(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength,
                                const char* utf8Field, int fieldLength, float* outX, float* outY, float* outZ,
                                float* outW) {
    std::byte* field =
        resolveComponentField(world, entity, utf8Tag, tagLength, utf8Field, fieldLength, ErasedField::Kind::Quat);
    if (not field) return 0;
    const glm::quat& value = *reinterpret_cast<glm::quat*>(field);
    *outX = value.x;
    *outY = value.y;
    *outZ = value.z;
    *outW = value.w;
    return 1;
}

int nativeSetComponentQuatField(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength,
                                const char* utf8Field, int fieldLength, float x, float y, float z, float w) {
    std::byte* field =
        resolveComponentField(world, entity, utf8Tag, tagLength, utf8Field, fieldLength, ErasedField::Kind::Quat);
    if (not field) return 0;
    *reinterpret_cast<glm::quat*>(field) = glm::quat(w, x, y, z);
    return 1;
}

int nativeGetComponentBoolField(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength,
                                const char* utf8Field, int fieldLength, int* outValue) {
    std::byte* field =
        resolveComponentField(world, entity, utf8Tag, tagLength, utf8Field, fieldLength, ErasedField::Kind::Bool);
    if (not field) return 0;
    *outValue = *reinterpret_cast<bool*>(field) ? 1 : 0;
    return 1;
}

int nativeSetComponentBoolField(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength,
                                const char* utf8Field, int fieldLength, int value) {
    std::byte* field =
        resolveComponentField(world, entity, utf8Tag, tagLength, utf8Field, fieldLength, ErasedField::Kind::Bool);
    if (not field) return 0;
    *reinterpret_cast<bool*>(field) = value != 0;
    return 1;
}

int nativeGetComponentIntField(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength,
                               const char* utf8Field, int fieldLength, int* outValue) {
    std::byte* field =
        resolveComponentField(world, entity, utf8Tag, tagLength, utf8Field, fieldLength, ErasedField::Kind::Int);
    if (not field) return 0;
    *outValue = *reinterpret_cast<int*>(field);
    return 1;
}

int nativeSetComponentIntField(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength,
                               const char* utf8Field, int fieldLength, int value) {
    std::byte* field =
        resolveComponentField(world, entity, utf8Tag, tagLength, utf8Field, fieldLength, ErasedField::Kind::Int);
    if (not field) return 0;
    *reinterpret_cast<int*>(field) = value;
    return 1;
}

int nativeGetComponentVector2Field(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength,
                                   const char* utf8Field, int fieldLength, float* outX, float* outY) {
    std::byte* field =
        resolveComponentField(world, entity, utf8Tag, tagLength, utf8Field, fieldLength, ErasedField::Kind::Vec2);
    if (not field) return 0;
    const glm::vec2& value = *reinterpret_cast<glm::vec2*>(field);
    *outX = value.x;
    *outY = value.y;
    return 1;
}

int nativeSetComponentVector2Field(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength,
                                   const char* utf8Field, int fieldLength, float x, float y) {
    std::byte* field =
        resolveComponentField(world, entity, utf8Tag, tagLength, utf8Field, fieldLength, ErasedField::Kind::Vec2);
    if (not field) return 0;
    *reinterpret_cast<glm::vec2*>(field) = glm::vec2(x, y);
    return 1;
}

int nativeGetComponentVector4Field(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength,
                                   const char* utf8Field, int fieldLength, float* outX, float* outY, float* outZ,
                                   float* outW) {
    std::byte* field =
        resolveComponentField(world, entity, utf8Tag, tagLength, utf8Field, fieldLength, ErasedField::Kind::Vec4);
    if (not field) return 0;
    const glm::vec4& value = *reinterpret_cast<glm::vec4*>(field);
    *outX = value.x;
    *outY = value.y;
    *outZ = value.z;
    *outW = value.w;
    return 1;
}

int nativeSetComponentVector4Field(uint64_t world, uint64_t entity, const char* utf8Tag, int tagLength,
                                   const char* utf8Field, int fieldLength, float x, float y, float z, float w) {
    std::byte* field =
        resolveComponentField(world, entity, utf8Tag, tagLength, utf8Field, fieldLength, ErasedField::Kind::Vec4);
    if (not field) return 0;
    *reinterpret_cast<glm::vec4*>(field) = glm::vec4(x, y, z, w);
    return 1;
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

void nativeAudioPlayOneShot(const char* utf8Clip, int length, float volume) {
    Aello::Audio::instance().playOneShot(std::string_view(utf8Clip, static_cast<size_t>(length)), volume);
}
uint64_t nativeAudioPlayLooping(const char* utf8Clip, int length, float volume) {
    return Aello::Audio::instance().playLooping(std::string_view(utf8Clip, static_cast<size_t>(length)), volume);
}
void nativeAudioStopVoice(uint64_t voice) {
    Aello::Audio::instance().stop(voice);
}
void nativeAudioPauseVoice(uint64_t voice) {
    Aello::Audio::instance().pause(voice);
}
void nativeAudioResumeVoice(uint64_t voice) {
    Aello::Audio::instance().resume(voice);
}
void nativeAudioSetVoiceVolume(uint64_t voice, float volume) {
    Aello::Audio::instance().setVolume(voice, volume);
}
int nativeAudioSpectrum(float* outBins, int numBins) {
    if (numBins <= 0) return 0;
    std::vector<float> bins = Aello::Audio::instance().spectrum(static_cast<size_t>(numBins));
    int written = std::min(numBins, static_cast<int>(bins.size()));
    for (int i = 0; i < written; ++i)
        outBins[i] = bins[static_cast<size_t>(i)];
    return written;
}

void nativeDestroyEntity(uint64_t world, uint64_t entity) {
    if (not Registry::find(world)) return;
    SceneCommands::instance().requestDestroy(unpackEntity(entity));
}

void nativeRenderSetTint(uint64_t world, uint64_t entity, float x, float y, float z) {
    if (not Registry::find(world)) return;
    SceneCommands::instance().requestTint(unpackEntity(entity), glm::vec3(x, y, z));
}

void nativeRenderSetMaterialFrame(uint64_t world, uint64_t entity, int index) {
    if (not Registry::find(world)) return;
    SceneCommands::instance().requestMaterialFrame(unpackEntity(entity), index);
}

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
    mEntryPoints.describePropertyCount = resolveEntryPoint<decltype(mEntryPoints.describePropertyCount)>(
        loadAssembly, assembly, "DescribePropertyCount");
    mEntryPoints.describePropertyAt =
        resolveEntryPoint<decltype(mEntryPoints.describePropertyAt)>(loadAssembly, assembly, "DescribePropertyAt");
    mEntryPoints.describeParameterDefault = resolveEntryPoint<decltype(mEntryPoints.describeParameterDefault)>(
        loadAssembly, assembly, "DescribeParameterDefault");
    mEntryPoints.setPropertyBool =
        resolveEntryPoint<decltype(mEntryPoints.setPropertyBool)>(loadAssembly, assembly, "SetPropertyBool");
    mEntryPoints.setPropertyInt =
        resolveEntryPoint<decltype(mEntryPoints.setPropertyInt)>(loadAssembly, assembly, "SetPropertyInt");
    mEntryPoints.setPropertyFloat =
        resolveEntryPoint<decltype(mEntryPoints.setPropertyFloat)>(loadAssembly, assembly, "SetPropertyFloat");
    mEntryPoints.setPropertyString =
        resolveEntryPoint<decltype(mEntryPoints.setPropertyString)>(loadAssembly, assembly, "SetPropertyString");
    mEntryPoints.setPropertyVector3 =
        resolveEntryPoint<decltype(mEntryPoints.setPropertyVector3)>(loadAssembly, assembly, "SetPropertyVector3");
    mEntryPoints.setPropertyEntity =
        resolveEntryPoint<decltype(mEntryPoints.setPropertyEntity)>(loadAssembly, assembly, "SetPropertyEntity");

    mNativeApi.getTransform = &nativeGetTransform;
    mNativeApi.getRigidBody = &nativeGetRigidBody;
    mNativeApi.getEntity = &nativeGetEntity;
    mNativeApi.getScriptHandle = &nativeGetScriptHandle;
    mNativeApi.findEntityByName = &nativeFindEntityByName;
    mNativeApi.findEntityById = &nativeFindEntityById;
    mNativeApi.getEntityId = &nativeGetEntityId;
    mNativeApi.findEntitiesByTag = &nativeFindEntitiesByTag;
    mNativeApi.getComponentByTag = &nativeGetComponentByTag;
    mNativeApi.getComponentFloatField = &nativeGetComponentFloatField;
    mNativeApi.setComponentFloatField = &nativeSetComponentFloatField;
    mNativeApi.getComponentStringField = &nativeGetComponentStringField;
    mNativeApi.setComponentStringField = &nativeSetComponentStringField;
    mNativeApi.getComponentVector3Field = &nativeGetComponentVector3Field;
    mNativeApi.setComponentVector3Field = &nativeSetComponentVector3Field;
    mNativeApi.getComponentQuatField = &nativeGetComponentQuatField;
    mNativeApi.setComponentQuatField = &nativeSetComponentQuatField;
    mNativeApi.getComponentBoolField = &nativeGetComponentBoolField;
    mNativeApi.setComponentBoolField = &nativeSetComponentBoolField;
    mNativeApi.getComponentIntField = &nativeGetComponentIntField;
    mNativeApi.setComponentIntField = &nativeSetComponentIntField;
    mNativeApi.getComponentVector2Field = &nativeGetComponentVector2Field;
    mNativeApi.setComponentVector2Field = &nativeSetComponentVector2Field;
    mNativeApi.getComponentVector4Field = &nativeGetComponentVector4Field;
    mNativeApi.setComponentVector4Field = &nativeSetComponentVector4Field;
    mNativeApi.inputKeyHeld = &nativeKeyHeld;
    mNativeApi.inputKeyPressed = &nativeKeyPressed;
    mNativeApi.inputKeyReleased = &nativeKeyReleased;
    mNativeApi.inputMousePosition = &nativeMousePosition;
    mNativeApi.log = &nativeLog;
    mNativeApi.audioPlayOneShot = &nativeAudioPlayOneShot;
    mNativeApi.audioPlayLooping = &nativeAudioPlayLooping;
    mNativeApi.audioStopVoice = &nativeAudioStopVoice;
    mNativeApi.audioPauseVoice = &nativeAudioPauseVoice;
    mNativeApi.audioResumeVoice = &nativeAudioResumeVoice;
    mNativeApi.audioSetVoiceVolume = &nativeAudioSetVoiceVolume;
    mNativeApi.audioSpectrum = &nativeAudioSpectrum;
    mNativeApi.destroyEntity = &nativeDestroyEntity;
    mNativeApi.renderSetTint = &nativeRenderSetTint;
    mNativeApi.renderSetMaterialFrame = &nativeRenderSetMaterialFrame;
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
