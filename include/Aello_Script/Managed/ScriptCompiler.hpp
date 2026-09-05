/**
 * @file ScriptCompiler.hpp
 * @author Shodan
 * @brief Builds a C# project to a .NET assembly by shelling out to `dotnet build`
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <filesystem>
#include <string>

namespace Aello::Script::ScriptCompiler {

/// @brief The outcome of a build
/// @ingroup cpp_api
struct Result {
    bool success = false;
    std::string log; ///< Combined stdout+stderr of `dotnet build`
};

/// @brief `dotnet build <csproj> -c Release -o <outputDir>`
/// @param csprojPath The C# project file
/// @param outputDir Where the built assembly + runtimeconfig.json are written
/// @return The build result (success flag + captured output)
Result build(const std::filesystem::path& csprojPath, const std::filesystem::path& outputDir);

} // namespace Aello::Script::ScriptCompiler
