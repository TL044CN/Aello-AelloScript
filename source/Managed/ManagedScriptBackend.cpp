/**
 * @file ManagedScriptBackend.cpp
 * @author Shodan
 * @brief Implementation of ManagedScriptBackend
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_Script/Managed/ManagedScriptBackend.hpp"

#include "Aello_Script/IScriptAsset.hpp"
#include "Aello_Script/IScriptBehavior.hpp"
#include "Aello_Script/Managed/ManagedApi.hpp"
#include "Aello_Script/Managed/ManagedBehavior.hpp"
#include "Aello_Script/Managed/ManagedRuntime.hpp"

#include <Aello/Core/Logger.hpp>

#include <algorithm>
#include <cstddef>
#include <utility>

namespace Aello::Script {

void ManagedScriptBackend::setScriptAsset(std::shared_ptr<IScriptAsset> asset) {
    mScriptAsset = std::move(asset);
    mAssemblyLoaded = false;
    load();
}

void ManagedScriptBackend::load() {
    ManagedRuntime::instance().ensureStarted();

    if (not mScriptAsset || mAssemblyLoaded) return;

    const std::string path = mScriptAsset->assemblyPath().string();
    int count = ManagedRuntime::instance().entryPoints().loadUserAssembly(path.c_str());
    if (count < 0) {
        AELLO_LOG_WARNING("ManagedScriptBackend", "Failed to load script assembly '{}'", path);
        return;
    }
    mAssemblyLoaded = true;
    AELLO_LOG_INFO("ManagedScriptBackend", "Loaded script assembly '{}' ({} behavior(s))", path, count);
}

void ManagedScriptBackend::unload() {
    mAssemblyLoaded = false;
}

std::unique_ptr<IScriptBehavior> ManagedScriptBackend::create(const std::string& script) {
    if (not ManagedRuntime::instance().started()) return nullptr;
    if (ManagedRuntime::instance().entryPoints().isBehavior(script.c_str()) == 0) return nullptr;
    return std::make_unique<ManagedBehavior>(script);
}

std::vector<std::string> ManagedScriptBackend::behaviorNames() const {
    if (not mAssemblyLoaded) return {};

    const ManagedEntryPoints& api = ManagedRuntime::instance().entryPoints();
    int count = api.behaviorCount();

    std::vector<std::string> names;
    names.reserve(static_cast<std::size_t>(std::max(count, 0)));
    char buffer[256];
    for (int i = 0; i < count; ++i) {
        if (api.behaviorNameAt(i, buffer, sizeof(buffer))) names.emplace_back(buffer);
    }
    return names;
}

std::vector<PropertyDescriptor> ManagedScriptBackend::describeProperties(const std::string& behaviorName) const {
    if (not mAssemblyLoaded) return {};

    const ManagedEntryPoints& api = ManagedRuntime::instance().entryPoints();
    int count = api.describePropertyCount(behaviorName.c_str());

    std::vector<PropertyDescriptor> descriptors;
    descriptors.reserve(static_cast<std::size_t>(std::max(count, 0)));
    char buffer[256];
    char defaultBuffer[256];
    for (int i = 0; i < count; ++i) {
        int typeTag = 0;
        if (not api.describePropertyAt(behaviorName.c_str(), i, buffer, sizeof(buffer), &typeTag)) continue;
        std::string defaultValue;
        if (api.describeParameterDefault(behaviorName.c_str(), i, defaultBuffer, sizeof(defaultBuffer)))
            defaultValue = defaultBuffer;
        descriptors.push_back(
            PropertyDescriptor{buffer, static_cast<ScriptPropertyType>(typeTag), std::move(defaultValue)});
    }
    return descriptors;
}

} // namespace Aello::Script
