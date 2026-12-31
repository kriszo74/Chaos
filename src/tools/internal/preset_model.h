// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include "chaos/tools/preset.h"

#include <cstddef>
#include <string>
#include <vector>

namespace chaos::tools::detail {

inline constexpr std::size_t presetSettingKeyCount = 7;

const char *presetSettingKey(std::size_t index);

bool validPresetIdentityText(const std::string &text, std::size_t maxBytes);

// Returns an empty string for a valid bounded UTF-8 identity text, otherwise
// the stable diagnostic code ("invalid-value" or "invalid-utf8").
std::string presetIdentityErrorCode(const std::string &text, std::size_t maxBytes);

// Shortest round-trip decimal representation with an explicit `.0` when a
// finite real would otherwise be written without a fraction or exponent.
bool formatPresetReal(double value, std::string &out);

bool parsePresetReal(const std::string &text, double &value);

std::vector<Diagnostic> validatePresetRevision(const PresetRevision &preset);

bool equalPresetSettings(const PresetSettings &left, const PresetSettings &right);
bool equalPresetRevision(const PresetRevision &left, const PresetRevision &right);

} // namespace chaos::tools::detail
