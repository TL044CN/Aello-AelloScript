/**
 * @file ScriptScaffold.hpp
 * @author Shodan
 * @brief Creates a buildable C# script project + starter scripts for a project's scripts/ dir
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

/// @brief Ensure `scriptsDir` has a buildable C# project: returns the first
///        `.csproj` already directly under it, or creates one ("Scripts.csproj",
///        referencing the SDK by a relative HintPath, copying the SDK assembly
///        alongside it) and returns that
/// @param scriptsDir The project's `scripts/` directory, created if missing
/// @return The `.csproj` path
/// @throws Exceptions::AelloException if the built Aello.Scripting.dll SDK
///         assembly can't be located to copy
std::filesystem::path ensureProject(const std::filesystem::path& scriptsDir);

/// @brief Create `scriptsDir/<className>.cs` from the starter Script template
/// @param scriptsDir The project's `scripts/` directory, created if missing
/// @param className The C# class name, also the new file's stem
/// @return The new source file's path
/// @throws Exceptions::AelloException if a file of that name already exists
std::filesystem::path createScript(const std::filesystem::path& scriptsDir, const std::string& className);

} // namespace Aello::Script::ScriptScaffold
