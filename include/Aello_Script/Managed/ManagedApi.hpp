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

namespace Aello::ECS {
struct Transform;
} // namespace Aello::ECS

namespace Aello {
using Transform = ECS::Transform;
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
/// @ingroup cpp_api
struct NativeApi {
    /// @brief The entity's Transform, or null
    Aello::Transform* (*getTransform)(void* registry, uint64_t entity);
    /// @brief The entity's Aello::Physics::RigidBody, or null (typed void* to
    ///        keep this header free of the physics dependency)
    void* (*getRigidBody)(void* registry, uint64_t entity);
    /// @brief Whether `entity` is still alive in `registry`
    /// @return A non-null (opaque, not dereferenceable) sentinel if the entity
    ///         is alive, null otherwise
    void* (*getEntity)(void* registry, uint64_t entity);
    /// @brief The entity's currently-live managed Script instance's GCHandle
    /// @return The handle, or null if the entity has no ScriptComponent, or
    ///         its behavior isn't a managed one
    void* (*getScriptHandle)(void* registry, uint64_t entity);
    /// @brief Look up an entity by its authored name (requires a NameComponent;
    ///        first match if more than one entity shares a name)
    /// @param registry The registry to search
    /// @param utf8Name The name to look for, UTF-8, not null terminated
    /// @param nameLength utf8Name's length in bytes
    /// @return The packed handle, or packEntity(Entity::ceInvalidIndex, 0) if
    ///         no entity currently has that name
    uint64_t (*findEntityByName)(void* registry, const char* utf8Name, int nameLength);
    /// @brief Look up an entity by its persistent id (Aello::Id, stable
    ///        across saves/reloads, always assigned, unlike a name)
    /// @param registry The registry to search
    /// @param id The persistent id to look for
    /// @return The packed handle, or packEntity(Entity::ceInvalidIndex, 0) if
    ///         no entity currently has that id
    uint64_t (*findEntityById)(void* registry, uint64_t id);
    /// @brief An entity's persistent id
    /// @param registry The registry to search
    /// @param entity The packed entity to look up
    /// @return The entity's Aello::Id, or 0 if it has none (an entity created
    ///         outside a World's own instantiation path, e.g. by a script)
    uint64_t (*getEntityId)(void* registry, uint64_t entity);
    /// @brief Look up every entity with a tag (requires a TagComponent whose
    ///        space-separated tags include `utf8Tag`)
    /// @param registry The registry to search
    /// @param utf8Tag The tag to look for, UTF-8, not null terminated
    /// @param tagLength utf8Tag's length in bytes
    /// @param outHandles Caller-owned buffer of packed handles, filled with
    ///        up to outCapacity matches
    /// @param outCapacity outHandles' capacity, in handles
    /// @return The total number of matches (may exceed outCapacity; only the
    ///         first outCapacity were written)
    int (*findEntitiesByTag)(void* registry, const char* utf8Tag, int tagLength, uint64_t* outHandles, int outCapacity);
    /// @brief Get a live pointer to a registered (AELLO_COMPONENT-marked)
    ///        component by its registry tag name, e.g. "Transform"/"RigidBody"
    /// @details Backs Entity.GetComponent<T>() for the POD-safe wrapper types
    ///          (TransformRef/RigidBodyRef) that overlay this pointer directly;
    ///          the pointer is only valid for the duration of the call it was
    ///          fetched in, same rule as getTransform()/getRigidBody()
    /// @param registry The registry to search
    /// @param entity The packed entity to look up
    /// @param utf8Tag The component's registry tag name, UTF-8, not null terminated
    /// @param tagLength utf8Tag's length in bytes
    /// @return The live component pointer, or null if the tag is unknown or
    ///         the entity doesn't have that component
    void* (*getComponentByTag)(void* registry, uint64_t entity, const char* utf8Tag, int tagLength);
    /// @brief Read a reflected float field of any registered component, by
    ///        component tag + field name (see getComponentByTag); backs the
    ///        camera-controller Ref wrapper types, whose fields aren't safe to
    ///        overlay directly since the component also has a std::string field
    /// @return 1 and writes outValue if the entity has that component and it
    ///         has a float field of that name, 0 otherwise
    int (*getComponentFloatField)(void* registry, uint64_t entity, const char* utf8Tag, int tagLength,
                                  const char* utf8Field, int fieldLength, float* outValue);
    /// @return 1 if the entity has that component and it has a float field of
    ///         that name, 0 otherwise
    int (*setComponentFloatField)(void* registry, uint64_t entity, const char* utf8Tag, int tagLength,
                                  const char* utf8Field, int fieldLength, float value);
    /// @return 1 and fills outUtf8 (truncated, null terminated) if the entity
    ///         has that component and it has a string field of that name, 0 otherwise
    int (*getComponentStringField)(void* registry, uint64_t entity, const char* utf8Tag, int tagLength,
                                   const char* utf8Field, int fieldLength, char* outUtf8, int outCapacity);
    /// @return 1 if the entity has that component and it has a string field of
    ///         that name, 0 otherwise
    int (*setComponentStringField)(void* registry, uint64_t entity, const char* utf8Tag, int tagLength,
                                   const char* utf8Field, int fieldLength, const char* utf8Value, int valueLength);
    /// @brief Read a reflected glm::vec3-kind field of any registered
    ///        component, by component tag + field name (see
    ///        getComponentFloatField for the general idea)
    /// @return 1 and writes outX/outY/outZ if the entity has that component
    ///         and it has a Vec3 field of that name, 0 otherwise
    int (*getComponentVector3Field)(void* registry, uint64_t entity, const char* utf8Tag, int tagLength,
                                    const char* utf8Field, int fieldLength, float* outX, float* outY, float* outZ);
    /// @return 1 if the entity has that component and it has a Vec3 field of
    ///         that name, 0 otherwise
    int (*setComponentVector3Field)(void* registry, uint64_t entity, const char* utf8Tag, int tagLength,
                                    const char* utf8Field, int fieldLength, float x, float y, float z);
    /// @brief As getComponentVector3Field, for a glm::quat-kind field
    /// @return 1 and writes outX/outY/outZ/outW if the entity has that
    ///         component and it has a Quat field of that name, 0 otherwise
    int (*getComponentQuatField)(void* registry, uint64_t entity, const char* utf8Tag, int tagLength,
                                 const char* utf8Field, int fieldLength, float* outX, float* outY, float* outZ,
                                 float* outW);
    /// @return 1 if the entity has that component and it has a Quat field of
    ///         that name, 0 otherwise
    int (*setComponentQuatField)(void* registry, uint64_t entity, const char* utf8Tag, int tagLength,
                                 const char* utf8Field, int fieldLength, float x, float y, float z, float w);
    /// @brief Read a reflected bool-kind field of any registered component, by
    ///        component tag + field name (see getComponentFloatField)
    /// @return 1 and writes outValue (0 or 1) if found, 0 otherwise
    int (*getComponentBoolField)(void* registry, uint64_t entity, const char* utf8Tag, int tagLength,
                                 const char* utf8Field, int fieldLength, int* outValue);
    /// @return 1 if found, 0 otherwise
    int (*setComponentBoolField)(void* registry, uint64_t entity, const char* utf8Tag, int tagLength,
                                 const char* utf8Field, int fieldLength, int value);
    /// @brief Read a reflected int-kind field of any registered component, by
    ///        component tag + field name (see getComponentFloatField)
    /// @return 1 and writes outValue if found, 0 otherwise
    int (*getComponentIntField)(void* registry, uint64_t entity, const char* utf8Tag, int tagLength,
                                const char* utf8Field, int fieldLength, int* outValue);
    /// @return 1 if found, 0 otherwise
    int (*setComponentIntField)(void* registry, uint64_t entity, const char* utf8Tag, int tagLength,
                                const char* utf8Field, int fieldLength, int value);
    /// @brief Read a reflected glm::vec2-kind field of any registered
    ///        component, by component tag + field name (see getComponentFloatField)
    /// @return 1 and writes outX/outY if found, 0 otherwise
    int (*getComponentVector2Field)(void* registry, uint64_t entity, const char* utf8Tag, int tagLength,
                                    const char* utf8Field, int fieldLength, float* outX, float* outY);
    /// @return 1 if found, 0 otherwise
    int (*setComponentVector2Field)(void* registry, uint64_t entity, const char* utf8Tag, int tagLength,
                                    const char* utf8Field, int fieldLength, float x, float y);
    /// @brief Read a reflected glm::vec4-kind field of any registered
    ///        component, by component tag + field name (see getComponentFloatField)
    /// @return 1 and writes outX/outY/outZ/outW if found, 0 otherwise
    int (*getComponentVector4Field)(void* registry, uint64_t entity, const char* utf8Tag, int tagLength,
                                    const char* utf8Field, int fieldLength, float* outX, float* outY, float* outZ,
                                    float* outW);
    /// @return 1 if found, 0 otherwise
    int (*setComponentVector4Field)(void* registry, uint64_t entity, const char* utf8Tag, int tagLength,
                                    const char* utf8Field, int fieldLength, float x, float y, float z, float w);
    /// @brief 1 if held, 0 otherwise (int, not bool, for a stable managed ABI)
    int (*inputKeyHeld)(int key);
    int (*inputKeyPressed)(int key);
    int (*inputKeyReleased)(int key);
    void (*inputMousePosition)(float outXy[2]);
    /// @brief level: 0 trace, 1 debug, 2 info, 3 warning, 4 error, 5 critical
    void (*log)(int level, const char* utf8, int length);
    /// @brief Play a clip once through Aello::Audio (utf8Clip is its AssetId/
    ///        path, not null terminated); a safe no-op if audio is unavailable
    void (*audioPlayOneShot)(const char* utf8Clip, int length, float volume);
    /// @brief Start looping a clip through Aello::Audio
    /// @return A voice handle for the audio*Voice() calls below, or 0 on failure
    uint64_t (*audioPlayLooping)(const char* utf8Clip, int length, float volume);
    /// @brief Stop and discard a looping voice from audioPlayLooping()
    void (*audioStopVoice)(uint64_t voice);
    void (*audioPauseVoice)(uint64_t voice);
    void (*audioResumeVoice)(uint64_t voice);
    void (*audioSetVoiceVolume)(uint64_t voice, float volume);
    /// @brief Fill outBins (numBins, 2-128) with the current audio spectrum
    /// @return The number of bins written (0 if unavailable)
    int (*audioSpectrum)(float* outBins, int numBins);
};

/// @brief The managed entry points, all [UnmanagedCallersOnly] on the C# side,
///        resolved with UNMANAGEDCALLERSONLY_METHOD
/// @ingroup cpp_api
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

    /// @return The number of [Serialized] fields `utf8BehaviorName`'s Script
    ///         subclass declares, or 0 if the name is unknown
    int (*describePropertyCount)(const char* utf8BehaviorName);
    /// @brief Describe one [Serialized] field of a behavior, independent of
    ///        any particular entity/instance
    /// @param utf8BehaviorName A name resolved by isBehavior()
    /// @param index The field's index; valid range is `[0, describePropertyCount(utf8BehaviorName))`
    /// @param outUtf8 Written with the field's name (truncated, null terminated)
    /// @param outCapacity outUtf8's size in bytes, including the null terminator
    /// @param outTypeTag Written with the field's Aello::Script::ScriptPropertyType,
    ///        cast to int (0 Bool, 1 Int, 2 Float, 3 String, 4 Vector3, 5 EntityRef)
    /// @return 1 if utf8BehaviorName/index are valid and both outputs were
    ///         written, 0 otherwise (including a field type this ABI doesn't support)
    int (*describePropertyAt)(const char* utf8BehaviorName, int index, char* outUtf8, int outCapacity, int* outTypeTag);
    /// @brief Set an instance's [Serialized] bool/int/float/string/Vector3
    ///        field by name: one entry point per value type, matching this
    ///        ABI's style elsewhere (getTransform/getRigidBody, and so on)
    /// @param handle A live handle from createBehavior()
    /// @param utf8Name The field's name, from describePropertyAt()
    /// @return 1 if `handle` has a [Serialized] field of that name and type, 0 otherwise
    /// @{
    int (*setPropertyBool)(void* handle, const char* utf8Name, int value);
    int (*setPropertyInt)(void* handle, const char* utf8Name, int value);
    int (*setPropertyFloat)(void* handle, const char* utf8Name, float value);
    int (*setPropertyString)(void* handle, const char* utf8Name, const char* utf8Value);
    int (*setPropertyVector3)(void* handle, const char* utf8Name, float x, float y, float z);
    /// @param packedEntity An already-resolved entity handle (e.g. from
    ///        findEntityById() on the native side; EntityRef properties are
    ///        authored as a persistent id, but applied as a resolved handle)
    int (*setPropertyEntity)(void* handle, const char* utf8Name, uint64_t packedEntity);
    /// @}
};

} // namespace Aello::Script
