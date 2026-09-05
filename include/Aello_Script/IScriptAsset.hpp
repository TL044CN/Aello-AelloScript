/**
 * @file IScriptAsset.hpp
 * @author Shodan
 * @brief ResourceManager asset for a C# gameplay project (or a prebuilt assembly)
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <Aello/Resource/IAsset.hpp>

#include <filesystem>

namespace Aello {
class ResourceManager;
}

namespace Aello::Script {

/// @brief A game's scripting assembly, sourced from a `.csproj` (built via
///        `dotnet build` on load/reload) or a prebuilt `.dll`
/// @details Registered with AssetTypeRegistry from a file-scope static in
///          AssetTypeRegistrations.cpp, so `ResourceManager::loadAny(".../Game.csproj")`
///          works whenever AelloScript and AelloEngine are linked together.
///          ManagedScriptBackend loads assemblyPath() into the CoreCLR runtime.
/// @ingroup cpp_api
class IScriptAsset final : public Aello::IAsset {
private:
    size_t hashSource() const;

    bool mIsProject = false;
    std::filesystem::path mAssemblyPath;

public:
    /// @param path A `.csproj` or a `.dll`
    /// @param resourceManager Unused today - present so ResourceManager::load()
    ///        picks the (path, ResourceManager&) constructor shape
    IScriptAsset(std::filesystem::path path, ResourceManager& resourceManager);

    void reload() override;
    bool isModified() const override;

    /// @brief The built (or, for a `.dll` source, the source) .NET assembly
    /// @return The assembly path
    const std::filesystem::path& assemblyPath() const;
};

} // namespace Aello::Script
