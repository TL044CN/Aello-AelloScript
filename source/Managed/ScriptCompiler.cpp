/**
 * @file ScriptCompiler.cpp
 * @author Shodan
 * @brief Implementation of ScriptCompiler
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_Script/Managed/ScriptCompiler.hpp"

#include <cstdio>
#include <sys/wait.h>

#ifndef AELLO_SCRIPT_DOTNET_PATH
#define AELLO_SCRIPT_DOTNET_PATH ""
#endif

namespace Aello::Script::ScriptCompiler {

namespace {

/// @brief Single-quote a string for safe interpolation into a shell command line
std::string shellQuote(const std::string& text) {
    std::string quoted = "'";
    for (char c : text) {
        if (c == '\'') {
            quoted += "'\\''";
        } else {
            quoted += c;
        }
    }
    quoted += "'";
    return quoted;
}

} // namespace

Result build(const std::filesystem::path& csprojPath, const std::filesystem::path& outputDir) {
    std::string dotnet = AELLO_SCRIPT_DOTNET_PATH;
    if (dotnet.empty()) {
        return Result{false, "No `dotnet` executable was found at CMake configure time."};
    }

    std::error_code ec;
    std::filesystem::create_directories(outputDir, ec);

    std::string command = shellQuote(dotnet) + " build " + shellQuote(csprojPath.string()) + " -c Release -o " +
                          shellQuote(outputDir.string()) + " --nologo -v quiet 2>&1";

    FILE* pipe = popen(command.c_str(), "r");
    if (not pipe) return Result{false, "Failed to launch `dotnet`."};

    std::string output;
    char buffer[512];
    while (fgets(buffer, sizeof(buffer), pipe))
        output += buffer;
    int status = pclose(pipe);
    bool success = WIFEXITED(status) && WEXITSTATUS(status) == 0;

    return Result{success, (success ? "Built successfully.\n" : "Build failed:\n") + output};
}

} // namespace Aello::Script::ScriptCompiler
