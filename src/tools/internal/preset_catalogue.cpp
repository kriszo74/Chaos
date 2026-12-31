// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/tools/preset.h"

#include "chaos/simulation/parameters.h"

#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace chaos::tools {
namespace {

ParameterType mapType(simulation::ParameterType type)
{
    switch (type) {
    case simulation::ParameterType::Real:
        return ParameterType::Real;
    case simulation::ParameterType::Integer:
        return ParameterType::Integer;
    case simulation::ParameterType::Boolean:
        return ParameterType::Boolean;
    case simulation::ParameterType::Choice:
        return ParameterType::Choice;
    }
    return ParameterType::Real;
}

ParameterScope mapScope(simulation::ParameterScope scope)
{
    switch (scope) {
    case simulation::ParameterScope::Simulation:
        return ParameterScope::Simulation;
    case simulation::ParameterScope::Pacing:
        return ParameterScope::Pacing;
    case simulation::ParameterScope::Observation:
        return ParameterScope::Observation;
    }
    return ParameterScope::Simulation;
}

ParameterDomain mapDomain(const simulation::ParameterDomain &domain)
{
    if (const auto *real = std::get_if<simulation::FiniteRealSet>(&domain))
        return FiniteRealSet{real->values};
    if (std::holds_alternative<simulation::NonNegativeFiniteReal>(domain))
        return NonNegativeFiniteReal{};
    if (const auto *integer = std::get_if<simulation::FiniteIntegerSet>(&domain))
        return FiniteIntegerSet{integer->values};
    if (std::holds_alternative<simulation::BooleanDomain>(domain))
        return BooleanDomain{};
    if (const auto *text = std::get_if<simulation::FiniteStringSet>(&domain))
        return FiniteStringSet{text->values};
    return NonNegativeFiniteReal{};
}

ParameterValue mapValue(const simulation::ParameterValue &value)
{
    if (const auto *real = std::get_if<double>(&value))
        return *real;
    if (const auto *integer = std::get_if<int>(&value))
        return *integer;
    if (const auto *boolean = std::get_if<bool>(&value))
        return *boolean;
    if (const auto *text = std::get_if<std::string>(&value))
        return *text;
    return 0.0;
}

} // namespace

std::vector<ParameterDefinition> presetCatalogue()
{
    std::vector<ParameterDefinition> definitions;
    definitions.reserve(7);
    for (const simulation::ParameterDefinition &source :
         simulation::parameterDefinitions()) {
        ParameterDefinition definition;
        definition.key = source.key;
        definition.type = mapType(source.type);
        definition.unit = source.unit;
        definition.domain = mapDomain(source.domain);
        definition.scope = mapScope(source.scope);
        definition.catalogueVersion = source.catalogueVersion;
        definition.shippedValue = mapValue(source.shippedValue);
        definition.fallbackValue = mapValue(source.fallbackValue);
        definitions.push_back(std::move(definition));
    }
    return definitions;
}

std::string presetCatalogueVersion()
{
    return std::string(simulation::parameterCatalogueVersion);
}

} // namespace chaos::tools
