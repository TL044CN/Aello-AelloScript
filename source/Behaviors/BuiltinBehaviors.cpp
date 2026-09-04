/**
 * @file BuiltinBehaviors.cpp
 * @author Shodan
 * @brief A handful of ready-to-use native behaviors, registered by name
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_Script/IScriptBehavior.hpp"
#include "Aello_Script/Native/NativeBehaviorMacros.hpp"
#include "Aello_Script/ScriptContext.hpp"

#include <Aello/Core/Input.hpp>
#include <Aello/ECS/Transform.hpp>

#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>

#include <cmath>

// GLFW arrow / WASD key codes, kept local so this file doesn't depend on GLFW
namespace {
constexpr int ceKeyW = 87;
constexpr int ceKeyA = 65;
constexpr int ceKeyS = 83;
constexpr int ceKeyD = 68;
constexpr int ceKeyRight = 262;
constexpr int ceKeyLeft = 263;
constexpr int ceKeyDown = 264;
constexpr int ceKeyUp = 265;
} // namespace

namespace Aello::Script {

namespace {

/// @brief Spins the entity about its local up axis at a fixed rate
class SpinBehavior : public IScriptBehavior {
public:
    void onUpdate(ScriptContext& context, float deltaTime) override {
        if (Transform* transform = context.tryTransform()) {
            constexpr float ceDegreesPerSecond = 90.0f;
            transform->orientation =
                glm::angleAxis(glm::radians(ceDegreesPerSecond) * deltaTime, glm::vec3(0.0f, 1.0f, 0.0f)) *
                transform->orientation;
        }
    }
};

/// @brief Bobs the entity up and down about its starting height
class BobBehavior : public IScriptBehavior {
public:
    void onCreate(ScriptContext& context) override {
        if (Transform* transform = context.tryTransform()) mBaseHeight = transform->position.y;
    }
    void onUpdate(ScriptContext& context, float /*deltaTime*/) override {
        if (Transform* transform = context.tryTransform()) {
            constexpr float ceAmplitude = 0.5f;
            constexpr float ceFrequency = 2.0f;
            transform->position.y = mBaseHeight + ceAmplitude * std::sin(ceFrequency * context.time());
        }
    }

private:
    float mBaseHeight = 0.0f;
};

/// @brief Moves the entity in the XZ plane from WASD / arrow-key input
class WasdMoveBehavior : public IScriptBehavior {
public:
    void onUpdate(ScriptContext& context, float deltaTime) override {
        Transform* transform = context.tryTransform();
        if (not transform) return;

        const Input& input = context.input();
        glm::vec3 direction{0.0f};
        if (input.keyHeld(ceKeyD) || input.keyHeld(ceKeyRight)) direction.x += 1.0f;
        if (input.keyHeld(ceKeyA) || input.keyHeld(ceKeyLeft)) direction.x -= 1.0f;
        if (input.keyHeld(ceKeyS) || input.keyHeld(ceKeyDown)) direction.z += 1.0f;
        if (input.keyHeld(ceKeyW) || input.keyHeld(ceKeyUp)) direction.z -= 1.0f;

        if (glm::dot(direction, direction) > 0.0f) {
            constexpr float ceSpeed = 4.0f;
            transform->position += glm::normalize(direction) * ceSpeed * deltaTime;
        }
    }
};

} // namespace

} // namespace Aello::Script

AELLO_NATIVE_BEHAVIOR("Spin", Aello::Script::SpinBehavior)
AELLO_NATIVE_BEHAVIOR("Bob", Aello::Script::BobBehavior)
AELLO_NATIVE_BEHAVIOR("WasdMove", Aello::Script::WasdMoveBehavior)
