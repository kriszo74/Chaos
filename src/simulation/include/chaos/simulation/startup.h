// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include "chaos/simulation/values/startup.h"

#include <string_view>
#include <vector>

namespace chaos::simulation {

struct StartupParseResult
{
    StartupSettings settings;
    std::vector<StartupDiagnostic> diagnostics;
};

// Decodes startup configuration bytes without any file I/O or Qt dependency.
// A read failure discards any partial bytes and returns every fallback value.
StartupParseResult parseStartup(std::string_view bytes, bool readFailed = false);

} // namespace chaos::simulation
