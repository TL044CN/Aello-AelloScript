/**
 * @file ScriptComponentRegistration.cpp
 * @author Shodan
 * @brief Registers ScriptComponent into ComponentRegistry by hand, extending
 *        the generic reflected entry with <Property> child XML for `properties`
 * @version 0.1
 * @date 2026-09-04
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "Aello_Script/ScriptComponent.hpp"

#include <Aello/Serialization/ComponentRegistry.hpp>
#include <Aello/Serialization/Xml.hpp>

#include <array>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

namespace Aello::Script {

namespace {

constexpr std::array<std::pair<std::string_view, ScriptPropertyType>, 6> ceTypeNames{{
    {"Bool", ScriptPropertyType::Bool},
    {"Int", ScriptPropertyType::Int},
    {"Float", ScriptPropertyType::Float},
    {"String", ScriptPropertyType::String},
    {"Vector3", ScriptPropertyType::Vector3},
    {"EntityRef", ScriptPropertyType::EntityRef},
}};

ScriptProperty parseProperty(xmlNode& element) {
    ScriptProperty property;
    property.name = Xml::requiredAttribute<std::string>(element, "name");
    property.type = Xml::enumValue<ScriptPropertyType>(Xml::requiredAttribute<std::string>(element, "type"),
                                                       ceTypeNames, "Script <Property> type");
    property.value =
        scriptPropertyValueFromString(property.type, Xml::requiredAttribute<std::string>(element, "value"));
    return property;
}

std::string writePropertyValue(const ScriptProperty& property) {
    switch (property.type) {
    case ScriptPropertyType::Bool:
        return std::get<bool>(property.value) ? "true" : "false";
    case ScriptPropertyType::Int:
        return std::to_string(std::get<int>(property.value));
    case ScriptPropertyType::Float:
        return std::to_string(std::get<float>(property.value));
    case ScriptPropertyType::String:
    case ScriptPropertyType::EntityRef:
        return std::get<std::string>(property.value);
    case ScriptPropertyType::Vector3: {
        const glm::vec3& vector = std::get<glm::vec3>(property.value);
        return std::to_string(vector.x) + " " + std::to_string(vector.y) + " " + std::to_string(vector.z);
    }
    }
    return {};
}

void readPropertiesXml(xmlNode& element, EntityData& data) {
    ScriptComponent component;
    if (const ScriptComponent* existing = data.get<ScriptComponent>()) component = *existing;
    component.properties.clear();

    Xml::forEachChildElement(element, [&](xmlNode& child) {
        if (Xml::name(child) != "Property") return;
        component.properties.push_back(parseProperty(child));
    });

    data.set<ScriptComponent>(std::move(component));
}

void writePropertiesXml(xmlNode& element, const EntityData& data) {
    const ScriptComponent* component = data.get<ScriptComponent>();
    if (not component) return;

    for (const ScriptProperty& property : component->properties) {
        xmlNode& propertyElement = Xml::addChild(element, "Property");
        Xml::setAttribute(propertyElement, "name", property.name);
        Xml::setAttribute(propertyElement, "type", std::string(Xml::enumName(property.type, ceTypeNames)));
        Xml::setAttribute(propertyElement, "value", writePropertyValue(property));
    }
}

/// @brief Registers ScriptComponent by hand, since it is not AELLO_COMPONENT-marked
/// @details Adds <Property> child XML read, write, and schema callbacks to the
///          standard reflected entry.
struct ScriptComponentRegistrar {
    ScriptComponentRegistrar() {
        ComponentRegistryEntry entry = makeComponentRegistryEntry<ScriptComponent>("Script");
        entry.readExtraXmlInto = &readPropertiesXml;
        entry.writeExtraXmlFrom = &writePropertiesXml;
        entry.extraSchemaFragment = "<xs:sequence><xs:element name=\"Property\" minOccurs=\"0\" "
                                    "maxOccurs=\"unbounded\"><xs:complexType>"
                                    "<xs:attribute name=\"name\" type=\"xs:string\" use=\"required\"/>"
                                    "<xs:attribute name=\"type\" type=\"xs:string\" use=\"required\"/>"
                                    "<xs:attribute name=\"value\" type=\"xs:string\" use=\"required\"/>"
                                    "</xs:complexType></xs:element></xs:sequence>";
        ComponentRegistry::instance().add(std::move(entry));
    }
} gScriptComponentRegistrar;

} // namespace

} // namespace Aello::Script
