/**
 * @file NativeBehaviorMacros.hpp
 * @author Shodan
 * @brief AELLO_NATIVE_BEHAVIOR - register a C++ IScriptBehavior by name
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#pragma once

#include <Aello_Script/IScriptBehavior.hpp>
#include <Aello_Script/Native/BehaviorRegistry.hpp>

#include <memory>

#define AELLO_NATIVE_BEHAVIOR_CAT_(a, b) a##b
#define AELLO_NATIVE_BEHAVIOR_CAT(a, b) AELLO_NATIVE_BEHAVIOR_CAT_(a, b)

/// @brief Register a default-constructible IScriptBehavior subclass under a
///        script name, so a ScriptComponent{ script = NAME } resolves to it
/// @details Put this at file scope in the .cpp that defines the behavior. `TYPE`
///          may be namespace-qualified. One static registrar per use, same shape
///          as the generated ComponentRegistrations.cpp.
/// @param NAME A string literal - the ScriptComponent::script value
/// @param TYPE The behavior class (must be default-constructible)
// clang-format off
#define AELLO_NATIVE_BEHAVIOR(NAME, TYPE)                                                                               \
    namespace {                                                                                                         \
    const bool AELLO_NATIVE_BEHAVIOR_CAT(gAelloNativeBehaviorRegistered_, __COUNTER__) = [] {                           \
        ::Aello::Script::BehaviorRegistry::instance().add(NAME, []() -> std::unique_ptr<::Aello::Script::IScriptBehavior> { \
            return std::make_unique<TYPE>();                                                                            \
        });                                                                                                            \
        return true;                                                                                                    \
    }();                                                                                                                \
    }
// clang-format on
