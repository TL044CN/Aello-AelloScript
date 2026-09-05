/**
 * @file ScriptSystemTests.cpp
 * @author Shodan
 * @brief Standalone check - ScriptSystem runs the behavior lifecycle, re-syncs
 *        against the registry, dispatches collisions, and Input rolls its edges
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#include <Aello_Script/Native/BehaviorRegistry.hpp>
#include <Aello_Script/Native/NativeBehaviorMacros.hpp>
#include <Aello_Script/Native/NativeScriptBackend.hpp>
#include <Aello_Script/SceneCommands.hpp>
#include <Aello_Script/ScriptComponent.hpp>
#include <Aello_Script/ScriptContext.hpp>
#include <Aello_Script/ScriptSystem.hpp>

#include <Aello/Core/Application.hpp>
#include <Aello/Core/Input.hpp>
#include <Aello/ECS/Registry.hpp>
#include <Aello/ECS/Transform.hpp>
#ifdef AELLO_SCRIPT_HAS_MANAGED
#include <Aello/Resource/AssetTypeRegistry.hpp>
#endif

#include <Aello_Physics/Contact.hpp>

#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

using namespace Aello;
using namespace Aello::Script;

std::unique_ptr<Aello::Application> Aello::Application::create() {
    return nullptr;
}

namespace {

int gCreates = 0;
int gUpdates = 0;
int gDestroys = 0;
int gCollisions = 0;

void resetCounters() {
    gCreates = gUpdates = gDestroys = gCollisions = 0;
}

struct SpinnerBehavior : IScriptBehavior {
    void onCreate(ScriptContext&) override {
        ++gCreates;
    }
    void onUpdate(ScriptContext& context, float deltaTime) override {
        ++gUpdates;
        if (Transform* transform = context.tryTransform()) {
            transform->orientation =
                glm::angleAxis(glm::radians(90.0f) * deltaTime, glm::vec3(0.0f, 1.0f, 0.0f)) * transform->orientation;
        }
    }
    void onCollision(ScriptContext&, Entity) override {
        ++gCollisions;
    }
    void onDestroy(ScriptContext&) override {
        ++gDestroys;
    }
};

struct SelfDestructBehavior : IScriptBehavior {
    void onCreate(ScriptContext& context) override {
        context.destroySelf();
    }
};

struct DestroyOnCollisionBehavior : IScriptBehavior {
    void onCollision(ScriptContext& context, Entity other) override {
        context.destroy(other);
    }
};

struct TintOnUpdateBehavior : IScriptBehavior {
    void onUpdate(ScriptContext& context, float) override {
        context.setTint(context.entity(), glm::vec3(1.0f, 0.0f, 0.0f));
    }
};

struct FrameOnUpdateBehavior : IScriptBehavior {
    void onUpdate(ScriptContext& context, float) override {
        context.setMaterialFrame(context.entity(), 3);
    }
};

} // namespace

AELLO_NATIVE_BEHAVIOR("Spinner", SpinnerBehavior)
AELLO_NATIVE_BEHAVIOR("SelfDestruct", SelfDestructBehavior)
AELLO_NATIVE_BEHAVIOR("DestroyOnCollision", DestroyOnCollisionBehavior)
AELLO_NATIVE_BEHAVIOR("TintOnUpdate", TintOnUpdateBehavior)
AELLO_NATIVE_BEHAVIOR("FrameOnUpdate", FrameOnUpdateBehavior)

namespace {

int gFailureCount = 0;

void check(bool condition, const std::string& description) {
    if (condition) return;
    ++gFailureCount;
    std::fprintf(stderr, "FAIL: %s\n", description.c_str());
}

Entity makeScriptEntity(Registry& registry, const std::string& script) {
    Entity entity = registry.create();
    registry.emplace<Transform>(entity, Transform{});
    registry.emplace<ScriptComponent>(entity, ScriptComponent{{}, script});
    return entity;
}

void testRotatesOnUpdate() {
    resetCounters();
    Registry registry;
    NativeScriptBackend backend;
    Input::instance().reset();
    Entity entity = makeScriptEntity(registry, "Spinner");

    ScriptSystem system(registry, backend, Input::instance());
    system.onWorldLoaded();
    check(gCreates == 1, "onCreate should run once from onWorldLoaded()");

    for (int i = 0; i < 5; ++i)
        system.update(0.1f);
    check(gUpdates == 5, "onUpdate should run once per update() call");

    const glm::quat& orientation = registry.get<Transform>(entity).orientation;
    check(orientation != glm::quat(1.0f, 0.0f, 0.0f, 0.0f), "Spinner should have rotated the Transform");
}

void testUnknownBehaviorIsInert() {
    resetCounters();
    Registry registry;
    NativeScriptBackend backend;
    makeScriptEntity(registry, "DoesNotExist");

    ScriptSystem system(registry, backend, Input::instance());
    system.onWorldLoaded();
    system.update(0.1f);
    check(gCreates == 0 && gUpdates == 0, "an unknown behavior name should never call any hook");
}

void testMidRunAddAndRemove() {
    resetCounters();
    Registry registry;
    NativeScriptBackend backend;
    ScriptSystem system(registry, backend, Input::instance());
    system.onWorldLoaded();

    Entity entity = makeScriptEntity(registry, "Spinner");
    system.update(0.1f);
    check(gCreates == 1, "adding a ScriptComponent mid-run should create its behavior on the next update()");

    registry.remove<ScriptComponent>(entity);
    system.update(0.1f);
    check(gDestroys == 1, "removing a ScriptComponent mid-run should destroy its behavior on the next update()");
}

void testEntityDestroyedMidRun() {
    resetCounters();
    Registry registry;
    NativeScriptBackend backend;
    Entity entity = makeScriptEntity(registry, "Spinner");

    ScriptSystem system(registry, backend, Input::instance());
    system.onWorldLoaded();
    registry.destroy(entity);
    system.update(0.1f);
    check(gDestroys == 1, "destroying the entity should destroy its behavior exactly once");
}

void testDestroyRequestsReachSceneCommands() {
    resetCounters();
    SceneCommands::instance().clear();
    Registry registry;
    NativeScriptBackend backend;

    Entity selfDestruct = makeScriptEntity(registry, "SelfDestruct");
    Entity target = registry.create();
    registry.emplace<Transform>(target, Transform{});
    Entity collider = makeScriptEntity(registry, "DestroyOnCollision");

    ScriptSystem system(registry, backend, Input::instance());
    system.onWorldLoaded(); // SelfDestruct queues itself in onCreate

    std::vector<Physics::Contact> contacts;
    Physics::Contact contact{};
    contact.a = collider;
    contact.b = target;
    contacts.push_back(contact);
    system.dispatchCollisions(contacts); // DestroyOnCollision queues `target`

    std::vector<Entity> requested = SceneCommands::instance().takeDestroyRequests();
    bool hasSelf = std::find(requested.begin(), requested.end(), selfDestruct) != requested.end();
    bool hasTarget = std::find(requested.begin(), requested.end(), target) != requested.end();
    check(hasSelf, "ScriptContext::destroySelf() enqueues the behavior's own entity in SceneCommands");
    check(hasTarget, "ScriptContext::destroy(other) enqueues the collision partner in SceneCommands");
    check(SceneCommands::instance().takeDestroyRequests().empty(), "takeDestroyRequests() clears the queue");
}

void testTintRequestsReachSceneCommands() {
    resetCounters();
    SceneCommands::instance().clear();
    Registry registry;
    NativeScriptBackend backend;
    Entity entity = makeScriptEntity(registry, "TintOnUpdate");

    ScriptSystem system(registry, backend, Input::instance());
    system.onWorldLoaded();
    system.update(0.016f);

    std::vector<SceneCommands::TintRequest> tints = SceneCommands::instance().takeTintRequests();
    check(tints.size() == 1 && tints[0].entity == entity && tints[0].color == glm::vec3(1.0f, 0.0f, 0.0f),
          "ScriptContext::setTint() enqueues the entity + colour in SceneCommands");
    // a second update with the same target coalesces, doesn't accumulate
    system.update(0.016f);
    system.update(0.016f);
    check(SceneCommands::instance().takeTintRequests().size() == 1, "repeated tint requests for one entity coalesce");
}

void testMaterialFrameRequestsReachSceneCommands() {
    resetCounters();
    SceneCommands::instance().clear();
    Registry registry;
    NativeScriptBackend backend;
    Entity entity = makeScriptEntity(registry, "FrameOnUpdate");

    ScriptSystem system(registry, backend, Input::instance());
    system.onWorldLoaded();
    system.update(0.016f);

    std::vector<SceneCommands::MaterialFrameRequest> frames = SceneCommands::instance().takeMaterialFrameRequests();
    check(frames.size() == 1 && frames[0].entity == entity && frames[0].index == 3,
          "ScriptContext::setMaterialFrame() enqueues the entity + frame index in SceneCommands");
    system.update(0.016f);
    system.update(0.016f);
    check(SceneCommands::instance().takeMaterialFrameRequests().size() == 1,
          "repeated material-frame requests for one entity coalesce");
}

void testScriptNameChanged() {
    resetCounters();
    Registry registry;
    NativeScriptBackend backend;
    Entity entity = makeScriptEntity(registry, "Spinner");

    ScriptSystem system(registry, backend, Input::instance());
    system.onWorldLoaded();
    check(gCreates == 1 && gDestroys == 0, "first Spinner instance created");

    registry.get<ScriptComponent>(entity).script = "Spinner"; // no change
    system.update(0.1f);
    check(gCreates == 1 && gDestroys == 0, "same name should not re-instantiate");

    registry.get<ScriptComponent>(entity).script = "DoesNotExist";
    system.update(0.1f);
    check(gDestroys == 1, "changing the script name should destroy the old instance");
    check(gCreates == 1, "the new (unknown) name creates nothing");
}

void testCollisionDispatch() {
    resetCounters();
    Registry registry;
    NativeScriptBackend backend;
    Entity a = makeScriptEntity(registry, "Spinner");
    Entity b = registry.create(); // no behavior

    ScriptSystem system(registry, backend, Input::instance());
    system.onWorldLoaded();

    std::vector<Physics::Contact> contacts{Physics::Contact{a, b, glm::vec3(0, 1, 0), 0.1f}};
    system.dispatchCollisions(contacts);
    check(gCollisions == 1, "onCollision should fire once for the entity that has a behavior");

    resetCounters();
    Entity c = registry.create();
    std::vector<Physics::Contact> noBehaviour{Physics::Contact{b, c, glm::vec3(0, 1, 0), 0.1f}};
    system.dispatchCollisions(noBehaviour);
    check(gCollisions == 0, "a contact between two behavior-less entities dispatches nothing");
}

void testShutdown() {
    resetCounters();
    Registry registry;
    NativeScriptBackend backend;
    makeScriptEntity(registry, "Spinner");
    makeScriptEntity(registry, "Spinner");

    ScriptSystem system(registry, backend, Input::instance());
    system.onWorldLoaded();
    check(gCreates == 2, "two Spinner instances created");

    system.shutdown();
    check(gDestroys == 2, "shutdown() destroys every live instance");
    system.shutdown();
    check(gDestroys == 2, "a second shutdown() is a no-op");
}

void testInputEdges() {
    Input& input = Input::instance();
    input.reset();

    input.feedKey(87 /* W */, 1 /* press */, 0);
    check(input.keyHeld(87), "W should be held after a press");
    check(input.keyPressed(87), "W should read as pressed on the press frame");
    check(not input.keyReleased(87), "W should not read as released");

    input.newFrame();
    check(input.keyHeld(87), "W should still be held after newFrame()");
    check(not input.keyPressed(87), "the press edge should clear on newFrame()");

    input.feedKey(87, 0 /* release */, 0);
    check(not input.keyHeld(87), "W should not be held after a release");
    check(input.keyReleased(87), "W should read as released on the release frame");

    input.feedScroll(0.0f, 3.0f);
    check(input.scrollDelta().y == 3.0f, "scroll should accumulate");
    input.newFrame();
    check(input.scrollDelta().y == 0.0f, "scroll delta should zero on newFrame()");
}

void testBuiltinBehaviorsRegistered() {
    std::vector<std::string> names = BehaviorRegistry::instance().names();
    auto has = [&](const char* name) {
        for (const std::string& n : names) {
            if (n == name) return true;
        }
        return false;
    };
    check(has("Spin"), "the Spin builtin should be registered");
    check(has("Bob"), "the Bob builtin should be registered");
    check(has("WasdMove"), "the WasdMove builtin should be registered");
}

#ifdef AELLO_SCRIPT_HAS_MANAGED
void testScriptAssetTypeRegistered() {
    check(AssetTypeRegistry::instance().findByExtension(".csproj") != nullptr,
          "IScriptAsset should be registered for .csproj (static registrar ran)");
    check(AssetTypeRegistry::instance().findByExtension(".dll") != nullptr,
          "IScriptAsset should be registered for .dll");
}
#endif

} // namespace

int main() {
    testBuiltinBehaviorsRegistered();
#ifdef AELLO_SCRIPT_HAS_MANAGED
    testScriptAssetTypeRegistered();
#endif
    testRotatesOnUpdate();
    testUnknownBehaviorIsInert();
    testMidRunAddAndRemove();
    testEntityDestroyedMidRun();
    testDestroyRequestsReachSceneCommands();
    testTintRequestsReachSceneCommands();
    testMaterialFrameRequestsReachSceneCommands();
    testScriptNameChanged();
    testCollisionDispatch();
    testShutdown();
    testInputEdges();

    if (gFailureCount > 0) {
        std::fprintf(stderr, "%d check(s) failed\n", gFailureCount);
        return 1;
    }
    std::printf("All script system checks passed\n");
    return 0;
}
