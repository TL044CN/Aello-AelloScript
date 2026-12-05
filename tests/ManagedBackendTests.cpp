/**
 * @file ManagedBackendTests.cpp
 * @author Shodan
 * @brief Standalone check - IScriptAsset builds a C# project, ManagedScriptBackend
 *        instantiates a Script subclass through the CoreCLR host, and ScriptSystem
 *        drives it
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#include <Aello_Script/IScriptAsset.hpp>
#include <Aello_Script/IScriptBehavior.hpp>
#include <Aello_Script/Managed/ManagedScriptBackend.hpp>
#include <Aello_Script/Managed/ScriptScaffold.hpp>
#include <Aello_Script/SceneCommands.hpp>
#include <Aello_Script/ScriptComponent.hpp>
#include <Aello_Script/ScriptSystem.hpp>

#include <Aello/Camera/CameraControllerComponents.hpp>
#include <Aello/Camera/CameraControllerSystem.hpp>
#include <Aello/Core/Application.hpp>
#include <Aello/Core/Id.hpp>
#include <Aello/Core/Input.hpp>
#include <Aello/ECS/EntityIdComponent.hpp>
#include <Aello/ECS/NameComponent.hpp>
#include <Aello/ECS/Registry.hpp>
#include <Aello/ECS/TagComponent.hpp>
#include <Aello/ECS/Transform.hpp>
#include <Aello/Renderer/CameraComponents.hpp>
#include <Aello/Renderer/LightComponents.hpp>
#include <Aello/Resource/ResourceManager.hpp>

#include <Aello_Physics/Components/RigidBody.hpp>

#include <algorithm>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

using namespace Aello;
using namespace Aello::Script;

std::unique_ptr<Aello::Application> Aello::Application::create() {
    return nullptr;
}

#ifndef AELLO_SCRIPT_TEST_CSPROJ
#error "AELLO_SCRIPT_TEST_CSPROJ must be defined by the module's CMakeLists.txt"
#endif

namespace {

int gFailureCount = 0;

void check(bool condition, const std::string& description) {
    if (condition) return;
    ++gFailureCount;
    std::fprintf(stderr, "FAIL: %s\n", description.c_str());
}

} // namespace

int main() {
    ResourceManager resourceManager;

    std::shared_ptr<IScriptAsset> asset;
    try {
        asset = resourceManager.loadAnyAs<IScriptAsset>(std::filesystem::path(AELLO_SCRIPT_TEST_CSPROJ));
    } catch (const std::exception& e) {
        std::fprintf(stderr, "FAIL: loadAny(TestScripts.csproj) threw: %s\n", e.what());
        return 1;
    }
    check(asset != nullptr, "loadAny() resolved the .csproj to an IScriptAsset (AssetTypeRegistry dispatch)");
    check(asset && not asset->assemblyPath().empty() && std::filesystem::exists(asset->assemblyPath()),
          "IScriptAsset built the assembly");
    if (not asset) return 1;

    ManagedScriptBackend backend;
    try {
        backend.setScriptAsset(asset);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "FAIL: ManagedScriptBackend::setScriptAsset() threw: %s\n", e.what());
        return 1;
    }

    // setScriptAsset() must load the assembly right away (not defer to the next
    // load() call), so the editor Inspector's script picker/property list work
    // before Play is ever pressed: this is the regression the "[Parameter]
    // values don't appear in the editor" bug report was actually about.
    std::vector<std::string> namesBeforeExplicitLoad = backend.behaviorNames();
    check(std::find(namesBeforeExplicitLoad.begin(), namesBeforeExplicitLoad.end(), "SpinScript") !=
              namesBeforeExplicitLoad.end(),
          "behaviorNames() already lists SpinScript right after setScriptAsset(), before any load() call");

    try {
        backend.load();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "FAIL: ManagedScriptBackend::load() threw: %s\n", e.what());
        return 1;
    }

    check(backend.create("SpinScript") != nullptr, "backend resolves the SpinScript behavior");
    check(backend.create("TestScripts.SpinScript") != nullptr, "backend resolves the fully-qualified name too");
    check(backend.create("NoSuchScript") == nullptr, "backend returns nullptr for an unknown name");

    std::vector<std::string> names = backend.behaviorNames();
    check(std::find(names.begin(), names.end(), "SpinScript") != names.end(),
          "behaviorNames() lists SpinScript for the editor picker");

    // Parameter defaults: describeProperties() carries each [Parameter] field's
    // C# initializer value (stringified), so the editor seeds the Inspector
    // with it instead of a zero (see ParameterDefaultProbeScript.cs).
    {
        std::vector<PropertyDescriptor> descs = backend.describeProperties("ParameterDefaultProbeScript");
        auto findDesc = [&](const std::string& n) -> const PropertyDescriptor* {
            for (const PropertyDescriptor& d : descs)
                if (d.name == n) return &d;
            return nullptr;
        };
        const PropertyDescriptor* speed = findDesc("Speed");
        const PropertyDescriptor* count = findDesc("Count");
        const PropertyDescriptor* flag = findDesc("Flag");
        const PropertyDescriptor* target = findDesc("Target");
        check(speed && std::get<float>(scriptPropertyValueFromString(speed->type, speed->defaultValue)) == 3.5f,
              "describeProperties() reports the float parameter's C# default 3.5");
        check(count && std::get<int>(scriptPropertyValueFromString(count->type, count->defaultValue)) == 5,
              "describeProperties() reports the int parameter's C# default 5");
        check(flag && std::get<bool>(scriptPropertyValueFromString(flag->type, flag->defaultValue)),
              "describeProperties() reports the bool parameter's C# default true");
        check(target && target->defaultValue.empty(), "an Entity parameter reports no default");
    }

    Registry registry;
    Entity entity = registry.create();
    registry.emplace<Transform>(entity, Transform{});
    registry.emplace<ScriptComponent>(entity, ScriptComponent{{}, "SpinScript"});

    ScriptSystem system(registry, backend, Input::instance());
    system.onWorldLoaded();
    for (int i = 0; i < 5; ++i)
        system.update(0.1f);

    const glm::quat& orientation = registry.get<Transform>(entity).orientation;
    check(orientation != glm::quat(1.0f, 0.0f, 0.0f, 0.0f), "the C# SpinScript rotated the Transform");

    system.shutdown();

    // Entity lookup: a "Target" entity (named, tagged, and given a persistent
    // id; all three opt-in) plus a FindProbeScript entity that exercises
    // Query.ByName()/ById()/ByTag() in OnCreate and signals the results
    // through its own Transform (see FindProbeScript.cs). Its own registry,
    // isolated from the SpinScript entity above. A second tagged entity
    // proves Query.ByTag() returns every match, not just the first.
    Registry lookupRegistry;
    Entity target = lookupRegistry.create();
    lookupRegistry.emplace<NameComponent>(target, "Target");
    lookupRegistry.emplace<TagComponent>(target, "probe-tag");
    Id targetId = generateId();
    lookupRegistry.emplace<EntityIdComponent>(target, targetId);
    lookupRegistry.emplace<Transform>(target, Transform{});

    Entity secondTagged = lookupRegistry.create();
    lookupRegistry.emplace<TagComponent>(secondTagged, "probe-tag");
    lookupRegistry.emplace<Transform>(secondTagged, Transform{});

    Entity probe = lookupRegistry.create();
    lookupRegistry.emplace<Transform>(probe, Transform{});
    lookupRegistry.emplace<ScriptComponent>(probe, ScriptComponent{{}, "FindProbeScript"});

    // Parameters: a PropertyProbeScript entity authoring one value per
    // supported type (see PropertyProbeScript.cs), including an EntityRef pointing
    // at the same "Target" entity above by its persistent id (stringified); proves
    // properties are applied before OnCreate runs.
    ScriptComponent propertyProbeComponent;
    propertyProbeComponent.script = "PropertyProbeScript";
    propertyProbeComponent.properties = {
        ScriptProperty{"FlagValue", ScriptPropertyType::Bool, true},
        ScriptProperty{"CountValue", ScriptPropertyType::Int, 7},
        ScriptProperty{"SpeedValue", ScriptPropertyType::Float, 2.5f},
        ScriptProperty{"LabelValue", ScriptPropertyType::String, std::string("hello")},
        ScriptProperty{"OffsetValue", ScriptPropertyType::Vector3, glm::vec3(1.0f, 2.0f, 3.0f)},
        ScriptProperty{"TargetValue", ScriptPropertyType::EntityRef, std::to_string(targetId)},
    };
    Entity propertyProbe = lookupRegistry.create();
    lookupRegistry.emplace<Transform>(propertyProbe, Transform{});
    lookupRegistry.emplace<ScriptComponent>(propertyProbe, propertyProbeComponent);

    // Cross-script reference: a "Receiver" entity plus a "Sender" entity that
    // finds it by name in OnUpdate and sets a public field directly on its live
    // ReceiverProbeScript instance via Entity.GetScript<T>(); see
    // SenderProbeScript.cs/ReceiverProbeScript.cs.
    Entity receiver = lookupRegistry.create();
    lookupRegistry.emplace<NameComponent>(receiver, "Receiver");
    lookupRegistry.emplace<Transform>(receiver, Transform{});
    lookupRegistry.emplace<ScriptComponent>(receiver, ScriptComponent{{}, "ReceiverProbeScript"});

    Entity sender = lookupRegistry.create();
    lookupRegistry.emplace<Transform>(sender, Transform{});
    lookupRegistry.emplace<ScriptComponent>(sender, ScriptComponent{{}, "SenderProbeScript"});

    ScriptSystem lookupSystem(lookupRegistry, backend, Input::instance());
    lookupSystem.onWorldLoaded();
    lookupSystem.update(0.1f);

    const Transform& probeTransform = lookupRegistry.get<Transform>(probe);
    check(probeTransform.position.x == 1.0f,
          "Query.ByName() resolved the \"Target\" entity by name, and it reported IsValid");
    check(probeTransform.position.y == 1.0f, "Query.ByName() returned null for a name no entity has");
    check(probeTransform.position.z == 1.0f, "Query.ById(target.Id) resolved to the same entity Query.ByName() did");
    check(probeTransform.scale.x == 2.0f, "Query.ByTag(\"probe-tag\") resolved both tagged entities");

    check(lookupRegistry.get<Transform>(propertyProbe).position.x == 1.0f,
          "every [Parameter] property (bool/int/float/string/Vector3/EntityRef) was applied before OnCreate ran");

    check(lookupRegistry.get<Transform>(sender).position.x == 1.0f,
          "Sender resolved Receiver's live ReceiverProbeScript instance via Entity.GetScript<T>()");

    // Receiver only sees the field Sender set on the frame after Sender set it.
    lookupSystem.update(0.1f);
    check(lookupRegistry.get<Transform>(receiver).scale.x == 2.0f,
          "the value Sender set through GetScript<T>() actually reached Receiver's own instance");

    lookupSystem.shutdown();

    // Reported bug repro: a camera entity driven by CameraControllerSystem
    // (OrbitCameraControllerComponent), plus a FollowerProbeScript entity that
    // reads the camera's Transform through a [Parameter] Entity field every
    // frame, mirroring the user's own testScript.cs exactly. Reported symptom:
    // the follower's copied position is correct on the first frame, then
    // becomes garbage on every subsequent frame.
    Registry followRegistry;

    Entity camera = followRegistry.create();
    followRegistry.emplace<Transform>(camera, Transform{});
    OrbitCameraControllerComponent orbitComponent;
    orbitComponent.distance = 8.0f;
    followRegistry.emplace<OrbitCameraControllerComponent>(camera, orbitComponent);
    Id cameraId = generateId();
    followRegistry.emplace<EntityIdComponent>(camera, cameraId);

    Entity follower = followRegistry.create();
    followRegistry.emplace<Transform>(follower, Transform{});
    ScriptComponent followerComponent;
    followerComponent.script = "FollowerProbeScript";
    followerComponent.properties = {
        ScriptProperty{"mFollowEntity", ScriptPropertyType::EntityRef, std::to_string(cameraId)},
    };
    followRegistry.emplace<ScriptComponent>(follower, followerComponent);

    CameraControllerSystem cameraSystem(followRegistry, Input::instance());
    ScriptSystem followScriptSystem(followRegistry, backend, Input::instance());
    followScriptSystem.onWorldLoaded();

    for (int frame = 0; frame < 5; ++frame) {
        cameraSystem.update(0.016f);
        followScriptSystem.update(0.016f);

        const glm::vec3& followerPosition = followRegistry.get<Transform>(follower).position;
        const glm::vec3& cameraPosition = followRegistry.get<Transform>(camera).position;
        check(glm::length(followerPosition - cameraPosition) < 0.01f,
              "frame " + std::to_string(frame) +
                  ": FollowerProbeScript's copied position matches the camera's real Transform");
    }
    followScriptSystem.shutdown();

    // Entity.GetComponent<T>(): RigidBodyRef (replacing TryGetRigidBody) and
    // OrbitCameraControllerRef, retargeting/redistancing an already-authored
    // camera from a script; the actual motivating use case (see
    // ComponentRefProbeScript.cs).
    Registry componentRefRegistry;

    Entity originalTarget = componentRefRegistry.create();
    componentRefRegistry.emplace<Transform>(originalTarget, Transform{});
    componentRefRegistry.emplace<NameComponent>(originalTarget, "OriginalTarget");
    Id originalTargetId = generateId();
    componentRefRegistry.emplace<EntityIdComponent>(originalTarget, originalTargetId);

    Entity newTarget = componentRefRegistry.create();
    componentRefRegistry.emplace<Transform>(newTarget, Transform{});
    componentRefRegistry.emplace<NameComponent>(newTarget, "NewTarget");
    Id newTargetId = generateId();
    componentRefRegistry.emplace<EntityIdComponent>(newTarget, newTargetId);

    Entity componentRefProbe = componentRefRegistry.create();
    componentRefRegistry.emplace<Transform>(componentRefProbe, Transform{});
    componentRefRegistry.emplace<Physics::RigidBody>(componentRefProbe, Physics::RigidBody{});
    OrbitCameraControllerComponent probeCameraComponent;
    probeCameraComponent.target = std::to_string(originalTargetId);
    componentRefRegistry.emplace<OrbitCameraControllerComponent>(componentRefProbe, probeCameraComponent);
    componentRefRegistry.emplace<ScriptComponent>(componentRefProbe, ScriptComponent{{}, "ComponentRefProbeScript"});

    ScriptSystem componentRefSystem(componentRefRegistry, backend, Input::instance());
    componentRefSystem.onWorldLoaded();
    componentRefSystem.update(0.016f);

    const Transform& componentRefTransform = componentRefRegistry.get<Transform>(componentRefProbe);
    check(componentRefTransform.position.x == 1.0f,
          "Entity.GetComponent<RigidBodyRef>() round-tripped a velocity write");
    check(componentRefTransform.position.y == 1.0f,
          "Entity.GetComponent<OrbitCameraControllerRef>().Target matched the authored target");
    check(componentRefTransform.position.z == 1.0f, "OrbitCameraControllerRef.Distance round-tripped a write");
    check(componentRefTransform.scale.x == 1.0f,
          "setting OrbitCameraControllerRef.Target retargeted the live component");

    componentRefSystem.shutdown();

    // Live retarget: mirrors a reported bug where a script sets
    // ThirdPersonCameraControllerRef.Target every frame on the same entity
    // CameraControllerSystem is already driving, in the same system order the
    // real editor uses (CameraControllerSystem then ScriptSystem; see
    // SceneViewportLayer::onUpdate()). Proves a script can retarget an
    // already-running camera, not just round-trip its own fields in isolation
    // like the componentRefRegistry test above does (see LiveRetargetProbeScript.cs).
    Registry retargetRegistry;

    Entity movingTarget = retargetRegistry.create();
    retargetRegistry.emplace<Transform>(movingTarget, glm::vec3(10.0f, 0.0f, 0.0f));
    Id movingTargetId = generateId();
    retargetRegistry.emplace<EntityIdComponent>(movingTarget, movingTargetId);

    Entity retargetCamera = retargetRegistry.create();
    retargetRegistry.emplace<Transform>(retargetCamera, glm::vec3(0.0f, 0.0f, 5.0f));
    retargetRegistry.emplace<ThirdPersonCameraControllerComponent>(retargetCamera,
                                                                   ThirdPersonCameraControllerComponent{});
    ScriptComponent retargetScriptComponent;
    retargetScriptComponent.script = "LiveRetargetProbeScript";
    retargetScriptComponent.properties = {
        ScriptProperty{"mFollowEntity", ScriptPropertyType::EntityRef, std::to_string(movingTargetId)},
    };
    retargetRegistry.emplace<ScriptComponent>(retargetCamera, retargetScriptComponent);

    CameraControllerSystem retargetCameraSystem(retargetRegistry, Input::instance());
    ScriptSystem retargetScriptSystem(retargetRegistry, backend, Input::instance());
    retargetScriptSystem.onWorldLoaded();

    for (int frame = 0; frame < 5; ++frame) {
        retargetCameraSystem.update(0.016f);
        retargetScriptSystem.update(0.016f);
    }

    const glm::vec3& retargetedCameraPosition = retargetRegistry.get<Transform>(retargetCamera).position;
    glm::vec3 expectedPosition = retargetRegistry.get<Transform>(movingTarget).position + glm::vec3(0.0f, 0.0f, 5.0f);
    check(glm::length(retargetedCameraPosition - expectedPosition) < 0.01f,
          "a script setting ThirdPersonCameraControllerRef.Target every frame actually retargets the live camera");

    retargetScriptSystem.shutdown();

    // Null-registry safety: a reported live crash traced to a never-assigned
    // [Parameter] Entity field (Registry stays IntPtr.Zero, Packed stays 0
    // when nothing was picked in the Inspector). Every native entry point
    // that takes a registry pointer now checks for null before dereferencing
    // it, so IsValid/Id/GetComponent<T>() all report "invalid" instead of
    // segfaulting the whole engine (see NullEntityProbeScript.cs).
    Registry nullEntityRegistry;
    Entity nullEntityProbe = nullEntityRegistry.create();
    nullEntityRegistry.emplace<Transform>(nullEntityProbe, Transform{});
    nullEntityRegistry.emplace<ScriptComponent>(nullEntityProbe, ScriptComponent{{}, "NullEntityProbeScript"});

    ScriptSystem nullEntitySystem(nullEntityRegistry, backend, Input::instance());
    nullEntitySystem.onWorldLoaded();

    const Transform& nullEntityTransform = nullEntityRegistry.get<Transform>(nullEntityProbe);
    check(nullEntityTransform.position.x == 1.0f, "a never-assigned Entity field reports IsValid == false");
    check(nullEntityTransform.position.y == 1.0f, "a never-assigned Entity field's Id reads 0, not a crash");
    check(nullEntityTransform.position.z == 1.0f,
          "GetComponent<RigidBodyRef>() on a never-assigned Entity reports IsValid == false");
    check(nullEntityTransform.scale.x == 1.0f,
          "GetComponent<OrbitCameraControllerRef>() on a never-assigned Entity reports IsValid == false");

    nullEntitySystem.shutdown();

    Registry storedRefRegistry;
    Entity storedRefTarget = storedRefRegistry.create();
    storedRefRegistry.emplace<Transform>(storedRefTarget, Transform{});
    storedRefRegistry.emplace<Physics::RigidBody>(storedRefTarget, Physics::RigidBody{});
    storedRefRegistry.emplace<NameComponent>(storedRefTarget, "StoredRefTarget");

    Entity storedRefProbe = storedRefRegistry.create();
    storedRefRegistry.emplace<Transform>(storedRefProbe, Transform{});
    storedRefRegistry.emplace<ScriptComponent>(storedRefProbe, ScriptComponent{{}, "StoredRefProbeScript"});

    ScriptSystem storedRefSystem(storedRefRegistry, backend, Input::instance());
    storedRefSystem.onWorldLoaded();

    for (int i = 0; i < 64; ++i) {
        Entity filler = storedRefRegistry.create();
        storedRefRegistry.emplace<Transform>(filler, Transform{});
        storedRefRegistry.emplace<Physics::RigidBody>(filler, Physics::RigidBody{});
    }
    storedRefSystem.update(0.016f);
    check(storedRefRegistry.get<Transform>(storedRefTarget).position.x == 5.0f,
          "a stored TransformRef still writes its entity after component storage grows");
    check(storedRefRegistry.get<Transform>(storedRefProbe).scale.x == 1.0f,
          "a stored RigidBodyRef stays valid after component storage grows");

    storedRefRegistry.destroy(storedRefTarget);
    Entity recycled = storedRefRegistry.create();
    storedRefRegistry.emplace<Transform>(recycled, Transform{});
    storedRefRegistry.emplace<Physics::RigidBody>(recycled, Physics::RigidBody{});
    check(recycled.index == storedRefTarget.index, "the new entity recycles the destroyed entity's index");
    check(storedRefRegistry.tryGet<Transform>(storedRefTarget) == nullptr, "tryGet() rejects a stale entity");

    storedRefSystem.update(0.016f);
    const Transform& storedRefResult = storedRefRegistry.get<Transform>(storedRefProbe);
    check(storedRefResult.scale.y == 1.0f, "stored refs report IsValid == false after their entity is destroyed");
    check(storedRefResult.scale.z == 1.0f, "access through a stale ref throws InvalidOperationException");
    check(storedRefRegistry.get<Transform>(recycled).position.x == 0.0f,
          "a stale ref does not write the entity that recycled its index");

    storedRefSystem.shutdown();

    Registry firstWorld;
    Entity firstWorldProbe = firstWorld.create();
    firstWorld.emplace<Transform>(firstWorldProbe, Transform{});
    firstWorld.emplace<ScriptComponent>(firstWorldProbe, ScriptComponent{{}, "WorldLifetimeProbeScript"});

    Registry secondWorld;
    Entity secondWorldProbe = secondWorld.create();
    secondWorld.emplace<Transform>(secondWorldProbe, Transform{});
    secondWorld.emplace<ScriptComponent>(secondWorldProbe, ScriptComponent{{}, "WorldLifetimeProbeScript"});

    ScriptSystem firstWorldSystem(firstWorld, backend, Input::instance());
    ScriptSystem secondWorldSystem(secondWorld, backend, Input::instance());
    firstWorldSystem.onWorldLoaded();
    secondWorldSystem.onWorldLoaded();

    firstWorld = Registry{};
    secondWorldSystem.update(0.016f);

    const Transform& secondWorldTransform = secondWorld.get<Transform>(secondWorldProbe);
    check(secondWorldTransform.position.x == 1.0f, "stored refs are invalid after their Registry is destroyed");
    check(secondWorldTransform.position.y == 1.0f, "access from a second thread throws InvalidOperationException");
    check(secondWorldTransform.position.z == 1.0f, "access on the hook thread still works");

    secondWorldSystem.shutdown();
    firstWorldSystem.shutdown();

    // TransformRef.Forward/Right/Up: verify they're mutually orthonormal and
    // match the engine's own camera convention (ICamera::getForward(), local
    // -Z), the basis camera-relative movement scripts depend on (see
    // TransformDirectionsProbeScript.cs).
    Registry directionsRegistry;

    Entity directionsCamera = directionsRegistry.create();
    directionsRegistry.emplace<Transform>(directionsCamera, Transform{});
    OrbitCameraControllerComponent directionsCameraComponent;
    directionsCameraComponent.distance = 5.0f;
    directionsRegistry.emplace<OrbitCameraControllerComponent>(directionsCamera, directionsCameraComponent);
    Id directionsCameraId = generateId();
    directionsRegistry.emplace<EntityIdComponent>(directionsCamera, directionsCameraId);

    Entity directionsProbe = directionsRegistry.create();
    directionsRegistry.emplace<Transform>(directionsProbe, Transform{});
    ScriptComponent directionsProbeComponent;
    directionsProbeComponent.script = "TransformDirectionsProbeScript";
    directionsProbeComponent.properties = {
        ScriptProperty{"mCamera", ScriptPropertyType::EntityRef, std::to_string(directionsCameraId)},
    };
    directionsRegistry.emplace<ScriptComponent>(directionsProbe, directionsProbeComponent);

    CameraControllerSystem directionsCameraSystem(directionsRegistry, Input::instance());
    ScriptSystem directionsScriptSystem(directionsRegistry, backend, Input::instance());
    directionsCameraSystem.update(0.016f);
    directionsScriptSystem.onWorldLoaded();

    const Transform& directionsProbeTransform = directionsRegistry.get<Transform>(directionsProbe);
    check(directionsProbeTransform.position.x == 1.0f, "TransformRef.Forward/Right/Up are mutually orthonormal");
    check(directionsProbeTransform.position.y == 1.0f,
          "TransformRef.Forward on a camera entity points toward what it's actually looking at");

    directionsScriptSystem.shutdown();

    // ComponentFieldAccess.GetVector3/SetVector3 against a real glm::vec3-kind
    // reflected field (PointLightComponent.color), and PerspectiveCameraRef no
    // longer throwing for FieldOfView/Position/Rotation; a reported live
    // crash spam traced to it looking for nonexistent "position"/"rotation"
    // fields on the camera component itself (see ComponentFieldVector3ProbeScript.cs).
    Registry vector3FieldRegistry;
    Entity vector3FieldProbe = vector3FieldRegistry.create();
    vector3FieldRegistry.emplace<Transform>(vector3FieldProbe, Transform{});
    vector3FieldRegistry.emplace<PointLightComponent>(vector3FieldProbe, PointLightComponent{});
    vector3FieldRegistry.emplace<PerspectiveCameraComponent>(vector3FieldProbe, PerspectiveCameraComponent{});
    vector3FieldRegistry.emplace<ScriptComponent>(vector3FieldProbe,
                                                  ScriptComponent{{}, "ComponentFieldVector3ProbeScript"});

    ScriptSystem vector3FieldSystem(vector3FieldRegistry, backend, Input::instance());
    vector3FieldSystem.onWorldLoaded();

    const Transform& vector3FieldTransform = vector3FieldRegistry.get<Transform>(vector3FieldProbe);
    check(vector3FieldTransform.position.x == 1.0f,
          "ComponentFieldAccess.GetVector3/SetVector3 round-trip a real Vec3-kind reflected field");
    check(vector3FieldTransform.position.y == 1.0f,
          "PerspectiveCameraRef.FieldOfView/Position/Rotation no longer throw");

    vector3FieldSystem.shutdown();

    // Aello.Audio API surface: with no audio device bound in the test harness
    // every call is a safe no-op, so this only asserts the managed<->native
    // audio entry points are wired and nothing throws (see AudioProbeScript.cs).
    Registry audioRegistry;
    Entity audioProbe = audioRegistry.create();
    audioRegistry.emplace<Transform>(audioProbe, Transform{});
    audioRegistry.emplace<ScriptComponent>(audioProbe, ScriptComponent{{}, "AudioProbeScript"});

    ScriptSystem audioSystem(audioRegistry, backend, Input::instance());
    audioSystem.onWorldLoaded();

    const Transform& audioProbeTransform = audioRegistry.get<Transform>(audioProbe);
    check(audioProbeTransform.position.x == 1.0f, "every Aello.Audio call completes without throwing");
    check(audioProbeTransform.position.y == 1.0f, "an unstarted looping voice reports IsValid == false");
    check(audioProbeTransform.position.z == 1.0f, "Audio.Spectrum(16) returns 16 values");

    audioSystem.shutdown();

    // Entity.Destroy() / Script.Destroy(): the request must reach the native
    // Aello::Script::SceneCommands channel (the editor drains it; see
    // DestroyProbeScript.cs which self-destroys in OnCreate).
    Aello::Script::SceneCommands::instance().clear();
    Registry destroyRegistry;
    Entity destroyProbe = destroyRegistry.create();
    destroyRegistry.emplace<Transform>(destroyProbe, Transform{});
    destroyRegistry.emplace<ScriptComponent>(destroyProbe, ScriptComponent{{}, "DestroyProbeScript"});

    ScriptSystem destroySystem(destroyRegistry, backend, Input::instance());
    destroySystem.onWorldLoaded();

    std::vector<Entity> destroyRequests = Aello::Script::SceneCommands::instance().takeDestroyRequests();
    check(std::find(destroyRequests.begin(), destroyRequests.end(), destroyProbe) != destroyRequests.end(),
          "a C# script calling Destroy() enqueues its entity in SceneCommands");

    destroySystem.shutdown();

    // Reload regression: rebuilding a script project at the same assembly path
    // must be read fresh, not served from a stale already-loaded assembly (the
    // collectible AssemblyLoadContext fix in Bridge.cs). Uses its own scratch
    // project, independent of the TestScripts fixture above.
    std::filesystem::path scratchDir = std::filesystem::temp_directory_path() / "aello_reload_test";
    std::error_code ec;
    std::filesystem::remove_all(scratchDir, ec);

    std::filesystem::path reloadCsproj;
    std::filesystem::path scriptPath;
    try {
        reloadCsproj = ScriptScaffold::ensureProject(scratchDir);
        scriptPath = ScriptScaffold::createScript(scratchDir, "ReloadProbeV1");
    } catch (const std::exception& e) {
        std::fprintf(stderr, "FAIL: reload test scaffold setup threw: %s\n", e.what());
        return 1;
    }

    ResourceManager reloadResourceManager;
    std::shared_ptr<IScriptAsset> reloadAsset;
    try {
        reloadAsset = reloadResourceManager.loadAnyAs<IScriptAsset>(reloadCsproj);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "FAIL: reload test initial build threw: %s\n", e.what());
        return 1;
    }
    check(reloadAsset != nullptr, "reload test: scratch project built");

    ManagedScriptBackend reloadBackend;
    reloadBackend.setScriptAsset(reloadAsset);
    reloadBackend.load();
    check(reloadBackend.create("ReloadProbeV1") != nullptr, "reload test: v1 class resolves after the first load");

    // Simulate an edit: swap which class the project defines, rebuild at the
    // same assembly path, and reload through the real ChromeLayer::rebuildScripts() path.
    std::filesystem::remove(scriptPath, ec);
    try {
        ScriptScaffold::createScript(scratchDir, "ReloadProbeV2");
        reloadAsset->reload();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "FAIL: reload test rebuild threw: %s\n", e.what());
        return 1;
    }
    reloadBackend.setScriptAsset(reloadAsset);
    reloadBackend.load();

    check(reloadBackend.create("ReloadProbeV2") != nullptr,
          "reload test: rebuilding at the same path picks up the code change");
    check(reloadBackend.create("ReloadProbeV1") == nullptr,
          "reload test: the old class is gone, not served from a stale cached assembly");

    if (gFailureCount > 0) {
        std::fprintf(stderr, "%d check(s) failed\n", gFailureCount);
        return 1;
    }
    std::printf("All managed backend checks passed\n");
    return 0;
}
