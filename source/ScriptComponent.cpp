/**
 * @file ScriptComponent.cpp
 * @author Shodan
 * @brief The shared <Property value="..."> string parse, used by the XML
 *        round-trip and the editor's parameter-default seeding
 * @version 0.1
 * @date 2026-09-05
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_Script/ScriptComponent.hpp"

#include <sstream>
#include <stdexcept>

namespace Aello::Script {

ScriptProperty::ValueType scriptPropertyValueFromString(ScriptPropertyType type, const std::string& text) {
    switch (type) {
    case ScriptPropertyType::Bool:
        return text == "true" || text == "1";
    case ScriptPropertyType::Int:
        try {
            return std::stoi(text);
        } catch (const std::exception&) {
            return 0;
        }
    case ScriptPropertyType::Float:
        try {
            return std::stof(text);
        } catch (const std::exception&) {
            return 0.0f;
        }
    case ScriptPropertyType::String:
    case ScriptPropertyType::EntityRef:
        return text;
    case ScriptPropertyType::Vector3: {
        glm::vec3 vector{0.0f};
        std::istringstream stream(text);
        stream >> vector.x >> vector.y >> vector.z;
        return vector;
    }
    }
    return {};
}

} // namespace Aello::Script
