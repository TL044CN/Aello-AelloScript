/**
 * @file CompositeScriptBackend.cpp
 * @author Shodan
 * @brief Implementation of CompositeScriptBackend
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_Script/CompositeScriptBackend.hpp"

#include "Aello_Script/IScriptBehavior.hpp"

namespace Aello::Script {

CompositeScriptBackend::CompositeScriptBackend(IScriptBackend* primary, IScriptBackend& fallback)
    : mPrimary(primary), mFallback(fallback) {}

void CompositeScriptBackend::load() {
    if (mPrimary) mPrimary->load();
    mFallback.load();
}

void CompositeScriptBackend::reload() {
    if (mPrimary) mPrimary->reload();
    mFallback.reload();
}

void CompositeScriptBackend::unload() {
    if (mPrimary) mPrimary->unload();
    mFallback.unload();
}

std::unique_ptr<IScriptBehavior> CompositeScriptBackend::create(const std::string& script) {
    if (mPrimary) {
        if (auto behavior = mPrimary->create(script)) return behavior;
    }
    return mFallback.create(script);
}

} // namespace Aello::Script
