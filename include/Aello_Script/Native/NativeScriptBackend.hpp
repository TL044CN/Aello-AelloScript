/**
 * @file NativeScriptBackend.hpp
 * @author Shodan
 * @brief IScriptBackend that resolves script names to C++ behaviors
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <Aello_Script/IScriptBackend.hpp>

#include <memory>
#include <string>

namespace Aello::Script {

class IScriptBehavior;

/// @brief The v1 backend: a script name is a BehaviorRegistry key naming a C++
///        IScriptBehavior subclass
/// @details Stateless and cheap - hold it as a plain member. load()/reload()/
///          unload() are the inherited no-ops.
/// @ingroup cpp_api
class NativeScriptBackend final : public IScriptBackend {
public:
    std::unique_ptr<IScriptBehavior> create(const std::string& script) override;
};

} // namespace Aello::Script
