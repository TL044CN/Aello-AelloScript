/**
 * @file ScriptScaffold.cpp
 * @author Shodan
 * @brief Implementation of ScriptScaffold
 * @version 0.1
 * @date 2026-09-05
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_Script/Managed/ScriptScaffold.hpp"

#include <Aello/Core/Exceptions.hpp>

#include <fstream>
#include <string_view>

#ifndef AELLO_SCRIPT_MANAGED_DLL_DIR
#define AELLO_SCRIPT_MANAGED_DLL_DIR ""
#endif

namespace Aello::Script::ScriptScaffold {

namespace {

constexpr std::string_view ceCsprojTemplate = R"XML(<Project Sdk="Microsoft.NET.Sdk">

  <PropertyGroup>
    <TargetFramework>net9.0</TargetFramework>
    <Nullable>enable</Nullable>
    <ImplicitUsings>disable</ImplicitUsings>
    <AllowUnsafeBlocks>true</AllowUnsafeBlocks>
    <EnableDynamicLoading>true</EnableDynamicLoading>
    <AppendTargetFrameworkToOutputPath>false</AppendTargetFrameworkToOutputPath>
  </PropertyGroup>

  <ItemGroup>
    <Reference Include="Aello.Scripting">
      <HintPath>lib/Aello.Scripting.dll</HintPath>
      <Private>false</Private>
    </Reference>
  </ItemGroup>

</Project>
)XML";

constexpr std::string_view ceScriptTemplate = R"CS(using System;
using System.Numerics;
using Aello;

namespace Game;

public class {CLASS_NAME} : Script
{
    protected override void OnCreate()
    {
        Log.Info("{CLASS_NAME} created");
    }

    protected override void OnUpdate(float deltaTime)
    {
    }
}
)CS";

/// @brief Substitute every "{CLASS_NAME}" placeholder in a template with `className`
std::string withClassName(std::string_view templateText, const std::string& className) {
    std::string result(templateText);
    constexpr std::string_view cePlaceholder = "{CLASS_NAME}";
    for (std::size_t pos = result.find(cePlaceholder); pos != std::string::npos;
         pos = result.find(cePlaceholder, pos + className.size())) {
        result.replace(pos, cePlaceholder.size(), className);
    }
    return result;
}

} // namespace

std::filesystem::path ensureProject(const std::filesystem::path& scriptsDir) {
    std::filesystem::create_directories(scriptsDir);

    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(scriptsDir, ec)) {
        if (entry.is_regular_file() && entry.path().extension() == ".csproj") return entry.path();
    }

    std::filesystem::path sdkDll = std::filesystem::path(AELLO_SCRIPT_MANAGED_DLL_DIR) / "Aello.Scripting.dll";
    if (not std::filesystem::exists(sdkDll)) {
        throw Exceptions::AelloException("Cannot scaffold a script project: the built Aello.Scripting.dll SDK "
                                         "assembly was not found at '" +
                                         sdkDll.string() + "'");
    }

    std::filesystem::path libDir = scriptsDir / "lib";
    std::filesystem::create_directories(libDir);
    std::filesystem::copy_file(sdkDll, libDir / "Aello.Scripting.dll",
                               std::filesystem::copy_options::overwrite_existing);

    // Best-effort: the XML doc comments (see <GenerateDocumentationFile> in
    // Aello.Scripting.csproj) sit next to the DLL when built; copying it
    // alongside is what gives VSCode/OmniSharp hover tooltips when this
    // scripts/ folder is opened on its own. Its absence (e.g. an older build)
    // just means no tooltips, not a broken project.
    std::filesystem::path sdkDoc = sdkDll;
    sdkDoc.replace_extension(".xml");
    if (std::filesystem::exists(sdkDoc)) {
        std::filesystem::copy_file(sdkDoc, libDir / "Aello.Scripting.xml",
                                   std::filesystem::copy_options::overwrite_existing);
    }

    std::filesystem::path csproj = scriptsDir / "Scripts.csproj";
    std::ofstream out(csproj, std::ios::binary | std::ios::trunc);
    out << ceCsprojTemplate;
    return csproj;
}

std::filesystem::path createScript(const std::filesystem::path& scriptsDir, const std::string& className) {
    std::filesystem::create_directories(scriptsDir);
    std::filesystem::path path = scriptsDir / (className + ".cs");
    if (std::filesystem::exists(path)) {
        throw Exceptions::AelloException("A script named '" + className + "' already exists at " + path.string());
    }

    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out << withClassName(ceScriptTemplate, className);
    return path;
}

} // namespace Aello::Script::ScriptScaffold
