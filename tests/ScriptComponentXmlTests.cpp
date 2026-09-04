/**
 * @file ScriptComponentXmlTests.cpp
 * @author Shodan
 * @brief Standalone check - ScriptComponent round-trips through entity/world XML
 *        and the generated schema knows the <Script> element
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#include <Aello/Core/Application.hpp>
#include <Aello/Core/Config.hpp>

#include <cstdio>
#include <memory>

std::unique_ptr<Aello::Application> Aello::Application::create() {
    return nullptr;
}

#ifndef AELLO_HAS_XML

int main() {
    std::printf("ScriptComponent XML checks skipped (engine built without libxml2)\n");
    return 0;
}

#else

#include <Aello_Script/ScriptComponent.hpp>

#include <Aello/Core/Exceptions.hpp>
#include <Aello/Resource/ResourceManager.hpp>
#include <Aello/World/IEntityAsset.hpp>
#include <Aello/World/IWorldAsset.hpp>

#include <filesystem>
#include <string>

using namespace Aello;
using namespace Aello::Script;

#ifndef AELLO_SCRIPT_TEST_FIXTURES_DIR
#error "AELLO_SCRIPT_TEST_FIXTURES_DIR must be defined by the module's CMakeLists.txt"
#endif

namespace {

int gFailureCount = 0;

void check(bool condition, const std::string& description) {
    if (condition) return;
    ++gFailureCount;
    std::fprintf(stderr, "FAIL: %s\n", description.c_str());
}

std::string fixture(const char* name) {
    return std::string(AELLO_SCRIPT_TEST_FIXTURES_DIR) + "/" + name;
}

void testEntityParsesAndRoundTripsScript() {
    ResourceManager resourceManager;
    IEntityAsset asset(fixture("spinner.entity.xml"), resourceManager);
    std::shared_ptr<const EntityData> data = asset.getData();

    const ScriptComponent* script = data->get<ScriptComponent>();
    check(script != nullptr, "entity should have a parsed Script component");
    if (script) check(script->script == "Spinner", "Script.script should be \"Spinner\"");

    std::filesystem::path roundTripPath = std::filesystem::temp_directory_path() / "aello_script_roundtrip.entity.xml";
    asset.save(*data, roundTripPath);
    IEntityAsset reloaded(roundTripPath, resourceManager);
    std::shared_ptr<const EntityData> reloadedData = reloaded.getData();
    std::filesystem::remove(roundTripPath);

    const ScriptComponent* reloadedScript = reloadedData->get<ScriptComponent>();
    check(reloadedScript != nullptr && reloadedScript->script == "Spinner",
          "round-tripped entity should still carry Script.script == \"Spinner\"");
}

void testWorldParsesAndRoundTripsInlineScript() {
    ResourceManager resourceManager;
    IWorldAsset asset(fixture("spinner.world.xml"), resourceManager);
    std::shared_ptr<const WorldData> data = asset.getData();

    check(data->entities.size() == 1, "world should have one placement");
    if (data->entities.size() != 1) return;
    const ScriptComponent* script = data->entities[0].inlineEntity.get<ScriptComponent>();
    check(script != nullptr && script->script == "Spinner",
          "inline placement should carry Script.script == \"Spinner\"");

    std::filesystem::path roundTripPath = std::filesystem::temp_directory_path() / "aello_script_roundtrip.world.xml";
    asset.save(*data, roundTripPath);
    IWorldAsset reloaded(roundTripPath, resourceManager);
    std::shared_ptr<const WorldData> reloadedData = reloaded.getData();
    std::filesystem::remove(roundTripPath);

    check(reloadedData->entities.size() == 1 &&
              reloadedData->entities[0].inlineEntity.get<ScriptComponent>() != nullptr &&
              reloadedData->entities[0].inlineEntity.get<ScriptComponent>()->script == "Spinner",
          "round-tripped world should still carry the inline Script component");
}

void testEntityRoundTripsScriptProperties() {
    EntityData data;
    data.name = "PropsHolder";

    ScriptComponent component;
    component.script = "PropertyProbeScript";
    component.properties = {
        ScriptProperty{"FlagValue", ScriptPropertyType::Bool, true},
        ScriptProperty{"CountValue", ScriptPropertyType::Int, 7},
        ScriptProperty{"SpeedValue", ScriptPropertyType::Float, 2.5f},
        ScriptProperty{"LabelValue", ScriptPropertyType::String, std::string("hello")},
        ScriptProperty{"OffsetValue", ScriptPropertyType::Vector3, glm::vec3(1.0f, 2.0f, 3.0f)},
        ScriptProperty{"TargetValue", ScriptPropertyType::EntityRef, std::string("8451203847502937461")},
    };
    data.set<ScriptComponent>(component);

    std::filesystem::path path = std::filesystem::temp_directory_path() / "aello_script_properties.entity.xml";
    IEntityAsset::writeNewFile(path, data);

    ResourceManager resourceManager;
    IEntityAsset asset(path, resourceManager);
    std::shared_ptr<const EntityData> reloadedData = asset.getData();
    std::filesystem::remove(path);

    const ScriptComponent* reloaded = reloadedData->get<ScriptComponent>();
    check(reloaded != nullptr, "entity with Script properties should parse");
    if (not reloaded) return;

    check(reloaded->script == "PropertyProbeScript", "round-tripped script name should match");
    check(reloaded->properties.size() == 6, "round-tripped Script should carry all 6 properties");

    auto find = [&](const std::string& name) -> const ScriptProperty* {
        for (const ScriptProperty& property : reloaded->properties)
            if (property.name == name) return &property;
        return nullptr;
    };

    const ScriptProperty* flag = find("FlagValue");
    check(flag && flag->type == ScriptPropertyType::Bool && std::get<bool>(flag->value) == true,
          "bool property round-trips");
    const ScriptProperty* offset = find("OffsetValue");
    check(offset && offset->type == ScriptPropertyType::Vector3 &&
              std::get<glm::vec3>(offset->value) == glm::vec3(1.0f, 2.0f, 3.0f),
          "Vector3 property round-trips");
    const ScriptProperty* target = find("TargetValue");
    check(target && target->type == ScriptPropertyType::EntityRef &&
              std::get<std::string>(target->value) == "8451203847502937461",
          "EntityRef property round-trips as its target's stringified persistent id, not a runtime handle");
}

void testWrongAttributeIsRejectedBySchema() {
    ResourceManager resourceManager;
    std::filesystem::path badPath = std::filesystem::temp_directory_path() / "aello_script_bad.entity.xml";
    {
        std::FILE* file = std::fopen(badPath.string().c_str(), "w");
        std::fputs("<?xml version=\"1.0\"?><Entity name=\"x\"><Script behavior=\"Spinner\"/></Entity>", file);
        std::fclose(file);
    }
    bool threw = false;
    try {
        IEntityAsset asset(badPath, resourceManager);
        (void)asset;
    } catch (const std::exception&) {
        threw = true;
    }
    std::filesystem::remove(badPath);
    check(threw, "<Script> with an unknown attribute should fail schema validation "
                 "(proves the generated schema picked the component up)");
}

} // namespace

int main() {
    testEntityParsesAndRoundTripsScript();
    testWorldParsesAndRoundTripsInlineScript();
    testEntityRoundTripsScriptProperties();
    testWrongAttributeIsRejectedBySchema();

    if (gFailureCount > 0) {
        std::fprintf(stderr, "%d check(s) failed\n", gFailureCount);
        return 1;
    }
    std::printf("All ScriptComponent XML checks passed\n");
    return 0;
}

#endif
