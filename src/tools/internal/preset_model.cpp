// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "preset_model.h"

#include "shared.h"

#include <charconv>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace chaos::tools {
namespace detail {

const char *presetSettingKey(std::size_t index)
{
    static const char *const keys[presetSettingKeyCount] = {
        "av",
        "resolution",
        "alternating_existence",
        "visible_phase_duration",
        "imperceptible_phase_duration",
        "frame_handling",
        "complementary_display",
    };
    return index < presetSettingKeyCount ? keys[index] : "";
}

bool validPresetIdentityText(const std::string &text, std::size_t maxBytes)
{
    if (text.empty() || text.size() > maxBytes || !validUtf8(text))
        return false;
    for (const unsigned char character : text) {
        if (character < 0x20 || character == 0x7F)
            return false;
    }
    return true;
}

std::string presetIdentityErrorCode(const std::string &text, std::size_t maxBytes)
{
    if (text.empty() || text.size() > maxBytes)
        return "invalid-value";
    if (!validUtf8(text))
        return "invalid-utf8";
    if (!validPresetIdentityText(text, maxBytes))
        return "invalid-value";
    return std::string();
}

bool formatPresetReal(double value, std::string &out)
{
    if (!std::isfinite(value))
        return false;
    char buffer[64];
    const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value);
    if (result.ec != std::errc{})
        return false;
    std::string text(buffer, result.ptr);
    bool hasDotOrExponent = false;
    for (const char character : text) {
        if (character == '.' || character == 'e' || character == 'E') {
            hasDotOrExponent = true;
            break;
        }
    }
    if (!hasDotOrExponent)
        text += ".0";
    out = std::move(text);
    return true;
}

bool parsePresetReal(const std::string &text, double &value)
{
    if (text.empty())
        return false;
    const char *first = text.data();
    const char *last = first + text.size();
    double parsed = 0.0;
    const auto result = std::from_chars(first, last, parsed, std::chars_format::general);
    if (result.ec != std::errc{} || result.ptr != last)
        return false;
    value = parsed;
    return true;
}

std::vector<Diagnostic> validatePresetRevision(const PresetRevision &preset)
{
    std::vector<Diagnostic> diagnostics;
    const auto add = [&](const char *field, const char *code) {
        diagnostics.push_back(Diagnostic{field, code});
    };

    if (preset.formatVersion != presetFormatVersion)
        add("format_version", "unsupported-format-version");
    if (preset.catalogueVersion != presetCatalogueVersion())
        add("catalogue_version", "unsupported-catalogue-version");

    const std::string idError =
        presetIdentityErrorCode(preset.presetId, maxPresetIdBytes);
    if (!idError.empty())
        add("preset_id", idError.c_str());

    if (preset.revision <= 0)
        add("revision", "invalid-value");

    const std::string nameError =
        presetIdentityErrorCode(preset.name, maxPresetNameBytes);
    if (!nameError.empty())
        add("name", nameError.c_str());

    const std::vector<ParameterDefinition> catalogue = presetCatalogue();
    const auto definitionFor = [&](const char *key) -> const ParameterDefinition * {
        for (const ParameterDefinition &definition : catalogue) {
            if (definition.key == key)
                return &definition;
        }
        return nullptr;
    };

    const auto realAllowed = [](const ParameterDomain &domain, double value) {
        if (!std::isfinite(value))
            return false;
        if (const auto *finite = std::get_if<FiniteRealSet>(&domain)) {
            for (const double allowed : finite->values) {
                if (value == allowed)
                    return true;
            }
            return false;
        }
        if (std::holds_alternative<NonNegativeFiniteReal>(domain))
            return value >= 0.0;
        return false;
    };
    const auto integerAllowed = [](const ParameterDomain &domain, int value) {
        if (const auto *finite = std::get_if<FiniteIntegerSet>(&domain)) {
            for (const int allowed : finite->values) {
                if (value == allowed)
                    return true;
            }
        }
        return false;
    };
    const auto stringAllowed = [](const ParameterDomain &domain, const std::string &value) {
        if (const auto *finite = std::get_if<FiniteStringSet>(&domain)) {
            for (const std::string &allowed : finite->values) {
                if (value == allowed)
                    return true;
            }
        }
        return false;
    };
    const auto booleanAllowed = [](const ParameterDomain &domain) {
        return std::holds_alternative<BooleanDomain>(domain);
    };

    const PresetSettings &settings = preset.settings;

    const ParameterDefinition *avDefinition = definitionFor("av");
    if (!avDefinition || !realAllowed(avDefinition->domain, settings.av) ||
        !representableAv(settings.av)) {
        add("settings.av", "invalid-value");
    }

    const ParameterDefinition *resolutionDefinition = definitionFor("resolution");
    bool resolutionAccepted =
        resolutionDefinition &&
        integerAllowed(resolutionDefinition->domain, settings.resolution);
    if (!resolutionAccepted && resolutionDefinition) {
        if (const auto *fallback = std::get_if<int>(&resolutionDefinition->fallbackValue))
            resolutionAccepted = settings.resolution == *fallback;
    }
    if (!resolutionAccepted)
        add("settings.resolution", "invalid-value");

    const ParameterDefinition *alternatingDefinition =
        definitionFor("alternating_existence");
    if (!alternatingDefinition ||
        !booleanAllowed(alternatingDefinition->domain)) {
        add("settings.alternating_existence", "invalid-value");
    }

    const ParameterDefinition *visibleDefinition =
        definitionFor("visible_phase_duration");
    if (!visibleDefinition ||
        !realAllowed(visibleDefinition->domain, settings.visiblePhaseDuration)) {
        add("settings.visible_phase_duration", "invalid-value");
    }
    const ParameterDefinition *imperceptibleDefinition =
        definitionFor("imperceptible_phase_duration");
    if (!imperceptibleDefinition ||
        !realAllowed(imperceptibleDefinition->domain,
                     settings.imperceptiblePhaseDuration)) {
        add("settings.imperceptible_phase_duration", "invalid-value");
    }

    const ParameterDefinition *handlingDefinition = definitionFor("frame_handling");
    std::string handlingText;
    if (settings.frameHandling == FrameHandling::Drop)
        handlingText = "drop";
    else if (settings.frameHandling == FrameHandling::Slowdown)
        handlingText = "slowdown";
    if (!handlingDefinition || handlingText.empty() ||
        !stringAllowed(handlingDefinition->domain, handlingText)) {
        add("settings.frame_handling", "invalid-value");
    }

    const ParameterDefinition *complementaryDefinition =
        definitionFor("complementary_display");
    if (!complementaryDefinition ||
        !booleanAllowed(complementaryDefinition->domain)) {
        add("settings.complementary_display", "invalid-value");
    }

    return diagnostics;
}

bool equalPresetSettings(const PresetSettings &left, const PresetSettings &right)
{
    return left.av == right.av && left.resolution == right.resolution &&
           left.alternatingExistence == right.alternatingExistence &&
           left.visiblePhaseDuration == right.visiblePhaseDuration &&
           left.imperceptiblePhaseDuration == right.imperceptiblePhaseDuration &&
           left.frameHandling == right.frameHandling &&
           left.complementaryDisplay == right.complementaryDisplay;
}

bool equalPresetRevision(const PresetRevision &left, const PresetRevision &right)
{
    return left.formatVersion == right.formatVersion &&
           left.catalogueVersion == right.catalogueVersion &&
           left.presetId == right.presetId && left.revision == right.revision &&
           left.name == right.name && equalPresetSettings(left.settings, right.settings);
}

} // namespace detail

bool operator==(const PresetSettings &left, const PresetSettings &right)
{
    return detail::equalPresetSettings(left, right);
}

bool operator!=(const PresetSettings &left, const PresetSettings &right)
{
    return !(left == right);
}

bool operator==(const PresetRevision &left, const PresetRevision &right)
{
    return detail::equalPresetRevision(left, right);
}

bool operator!=(const PresetRevision &left, const PresetRevision &right)
{
    return !(left == right);
}

std::vector<Diagnostic> validatePreset(const PresetRevision &preset)
{
    return detail::validatePresetRevision(preset);
}

} // namespace chaos::tools
