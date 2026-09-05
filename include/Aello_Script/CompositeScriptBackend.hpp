/**
 * @file CompositeScriptBackend.hpp
 * @author Shodan
 * @brief An IScriptBackend that tries a primary backend, then a fallback
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include "Aello_Script/IScriptBackend.hpp"

#include <memory>
#include <string>

namespace Aello::Script {

class IScriptBehavior;

/// @brief Tries a primary backend, then a fallback, so C# scripts and native
///        builtins work together
/// @details load(), reload(), and unload() run on both, primary first. create()
///          returns the primary behavior if there is one, otherwise the fallback.
/// @ingroup cpp_api
class CompositeScriptBackend final : public IScriptBackend {
private:
    IScriptBackend* mPrimary;
    IScriptBackend& mFallback;

public:
    /// @param primary Tried first. May be nullptr.
    /// @param fallback Used when primary is null or returns no behavior
    CompositeScriptBackend(IScriptBackend* primary, IScriptBackend& fallback);

    void load() override;
    void reload() override;
    void unload() override;

    std::unique_ptr<IScriptBehavior> create(const std::string& script) override;
};

} // namespace Aello::Script
