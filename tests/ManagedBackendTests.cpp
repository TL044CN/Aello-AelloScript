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
#include <Aello_Script/ScriptComponent.hpp>
#include <Aello_Script/ScriptSystem.hpp>

#include <Aello/Core/Application.hpp>
#include <Aello/Core/Input.hpp>
#include <Aello/ECS/Registry.hpp>
#include <Aello/ECS/Transform.hpp>
#include <Aello/Resource/ResourceManager.hpp>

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
    backend.setScriptAsset(asset);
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

    if (gFailureCount > 0) {
        std::fprintf(stderr, "%d check(s) failed\n", gFailureCount);
        return 1;
    }
    std::printf("All managed backend checks passed\n");
    return 0;
}
