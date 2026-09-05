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

/// @brief Resolves a script name as a BehaviorRegistry key that names a C++
///        IScriptBehavior subclass
/// @details Stateless. Hold it as a plain member.
/// @ingroup cpp_api
class NativeScriptBackend final : public IScriptBackend {
public:
    std::unique_ptr<IScriptBehavior> create(const std::string& script) override;
};

} // namespace Aello::Script
