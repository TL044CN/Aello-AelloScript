/**
 * @file NativeScriptBackend.cpp
 * @author Shodan
 * @brief Implementation of NativeScriptBackend
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_Script/Native/NativeScriptBackend.hpp"

#include "Aello_Script/IScriptBehavior.hpp"
#include "Aello_Script/Native/BehaviorRegistry.hpp"

namespace Aello::Script {

std::unique_ptr<IScriptBehavior> NativeScriptBackend::create(const std::string& script) {
    BehaviorRegistry::Factory factory = BehaviorRegistry::instance().find(script);
    return factory ? factory() : nullptr;
}

} // namespace Aello::Script
