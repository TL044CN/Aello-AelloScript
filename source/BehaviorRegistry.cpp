/**
 * @file BehaviorRegistry.cpp
 * @author Shodan
 * @brief Implementation of BehaviorRegistry
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_Script/Native/BehaviorRegistry.hpp"

namespace Aello::Script {

BehaviorRegistry& BehaviorRegistry::instance() {
    static BehaviorRegistry registry;
    return registry;
}

void BehaviorRegistry::add(std::string name, Factory factory) {
    for (auto& [existingName, existingFactory] : mFactories) {
        if (existingName == name) {
            existingFactory = factory;
            return;
        }
    }
    mFactories.emplace_back(std::move(name), factory);
}

BehaviorRegistry::Factory BehaviorRegistry::find(const std::string& name) const {
    for (const auto& [existingName, factory] : mFactories) {
        if (existingName == name) return factory;
    }
    return nullptr;
}

std::vector<std::string> BehaviorRegistry::names() const {
    std::vector<std::string> out;
    out.reserve(mFactories.size());
    for (const auto& [name, factory] : mFactories)
        out.push_back(name);
    return out;
}

} // namespace Aello::Script
