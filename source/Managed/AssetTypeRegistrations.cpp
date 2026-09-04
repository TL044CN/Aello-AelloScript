/**
 * @file AssetTypeRegistrations.cpp
 * @author Shodan
 * @brief Slots IScriptAsset into the engine's AssetTypeRegistry from a static
 *        initializer - so `.csproj`/`.dll` become ResourceManager asset types
 *        whenever AelloScript and AelloEngine are linked together
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_Script/IScriptAsset.hpp"

#include <Aello/Resource/AssetTypeRegistry.hpp>
#include <Aello/Resource/ResourceManager.hpp>

#include <typeindex>

namespace {

std::shared_ptr<Aello::IAsset> makeScriptAsset(const std::filesystem::path& path,
                                               Aello::ResourceManager& resourceManager) {
    return resourceManager.load<Aello::Script::IScriptAsset>(path);
}

struct ScriptAssetTypeRegistrar {
    ScriptAssetTypeRegistrar() {
        using Aello::AssetTypeRegistry;
        std::type_index type(typeid(Aello::Script::IScriptAsset));
        AssetTypeRegistry::instance().add({".csproj", type, "Script", &makeScriptAsset});
        AssetTypeRegistry::instance().add({".dll", type, "Script", &makeScriptAsset});
    }
} gScriptAssetTypeRegistrar;

} // namespace
