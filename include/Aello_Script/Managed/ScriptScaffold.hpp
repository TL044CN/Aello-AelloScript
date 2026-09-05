/**
 * @file ScriptScaffold.hpp
 * @author Shodan
 * @brief Creates a buildable C# script project and starter scripts in a project's scripts/ directory
 * @version 0.1
 * @date 2026-09-05
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <filesystem>
#include <string>

namespace Aello::Script::ScriptScaffold {

/// @brief Makes sure `scriptsDir` has a buildable C# project
/// @details Returns the first `.csproj` directly under `scriptsDir`. If there is
///          none, creates "Scripts.csproj" with a copy of the SDK assembly and
///          returns that.
/// @param scriptsDir The project's `scripts/` directory, created if missing
/// @return The `.csproj` path
/// @throws Exceptions::AelloException if it cannot find the built
///         Aello.Scripting.dll SDK assembly to copy
std::filesystem::path ensureProject(const std::filesystem::path& scriptsDir);

/// @brief Creates `scriptsDir/<className>.cs` from the starter Script template
/// @param scriptsDir The project's `scripts/` directory, created if missing
/// @param className The C# class name, also the new file's stem
/// @return The new source file's path
/// @throws Exceptions::AelloException if a file of that name already exists
std::filesystem::path createScript(const std::filesystem::path& scriptsDir, const std::string& className);

} // namespace Aello::Script::ScriptScaffold
