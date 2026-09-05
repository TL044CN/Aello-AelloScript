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

/// @brief A game scripting assembly, from a `.csproj` or a prebuilt `.dll`
/// @details A `.csproj` is built with `dotnet build` on load and reload.
///          ManagedScriptBackend loads assemblyPath() into the CoreCLR runtime.
/// @ingroup cpp_api
class IScriptAsset final : public Aello::IAsset {
private:
    size_t hashSource() const;

    bool mIsProject = false;
    std::filesystem::path mAssemblyPath;

public:
    /// @param path A `.csproj` or a `.dll`
    /// @param resourceManager Unused. It makes ResourceManager::load() pick the
    ///        (path, ResourceManager&) constructor.
    IScriptAsset(std::filesystem::path path, ResourceManager& resourceManager);

    void reload() override;
    bool isModified() const override;

    /// @brief The built .NET assembly, or the source `.dll` itself
    /// @return The assembly path
    const std::filesystem::path& assemblyPath() const;
};

} // namespace Aello::Script
