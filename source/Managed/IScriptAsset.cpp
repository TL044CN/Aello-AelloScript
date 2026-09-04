/**
 * @file IScriptAsset.cpp
 * @author Shodan
 * @brief Implementation of IScriptAsset
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_Script/IScriptAsset.hpp"

#include "Aello_Script/Managed/ScriptCompiler.hpp"

#include <Aello/Core/Exceptions.hpp>

#include <cctype>
#include <fstream>
#include <span>
#include <sstream>
#include <string>

namespace Aello::Script {

namespace {

std::string lowerExtension(const std::filesystem::path& path) {
    std::string ext = path.extension().string();
    for (char& c : ext)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return ext;
}

std::string readText(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    std::stringstream stream;
    stream << file.rdbuf();
    return stream.str();
}

} // namespace

IScriptAsset::IScriptAsset(std::filesystem::path path, ResourceManager& /*resourceManager*/)
    : IAsset(std::move(path)), mIsProject(lowerExtension(mPath) == ".csproj") {
    reload();
}

size_t IScriptAsset::hashSource() const {
    std::string combined = readText(mPath);

    if (mIsProject) {
        // Fingerprint the whole project: the .csproj plus every .cs under its dir.
        std::error_code ec;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(
                 mPath.parent_path(), std::filesystem::directory_options::none, ec)) {
            if (ec) break;
            if (not entry.is_regular_file() || entry.path().extension() != ".cs") continue;
            const std::string p = entry.path().string();
            if (p.find("/obj/") != std::string::npos || p.find("/bin/") != std::string::npos) continue;
            combined += entry.path().filename().string();
            combined += readText(entry.path());
        }
    }

    return hashBytes(std::as_bytes(std::span(combined)));
}

void IScriptAsset::reload() {
    if (not std::filesystem::exists(mPath)) {
        throw Exceptions::AssetException("Script asset not found: " + mPath.string());
    }

    if (mIsProject) {
        std::filesystem::path outputDir = mPath.parent_path() / "bin" / "aello";
        ScriptCompiler::Result result = ScriptCompiler::build(mPath, outputDir);
        if (not result.success) {
            throw Exceptions::AssetException("Failed to build script project '" + mPath.string() + "':\n" + result.log);
        }
        mAssemblyPath = outputDir / (mPath.stem().string() + ".dll");
        if (not std::filesystem::exists(mAssemblyPath)) {
            throw Exceptions::AssetException("Script project '" + mPath.string() + "' built but '" +
                                             mAssemblyPath.string() + "' is missing");
        }
    } else {
        mAssemblyPath = mPath;
    }

    syncDiskState(hashSource());
}

bool IScriptAsset::isModified() const {
    return hashSource() != mContentHash;
}

const std::filesystem::path& IScriptAsset::assemblyPath() const {
    return mAssemblyPath;
}

} // namespace Aello::Script
