// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include "chaos/tools/preset.h"

#include <string>
#include <string_view>

namespace chaos::tools::detail {

PresetDocumentResult decodeTomlPreset(std::string_view bytes);
std::string encodeTomlPreset(const PresetRevision &preset);

} // namespace chaos::tools::detail
