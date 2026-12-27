// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace chaos::simulation {

// Pacing mode: Drop keeps real time and skips late frames; Slowdown displays
// every frame even when rendering takes longer.
enum class FrameHandling { Drop, Slowdown };

// Validated simulation startup settings (effective resolution and the
// validated alternation group). Display settings never enter geometry.
struct SimulationConfig
{
    int resolution = 1;
    bool alternatingExistence = false;
};

struct DisplaySettings
{
    int previewCount = 4;
    bool complementaryDisplay = false;
};

struct StartupSettings
{
    SimulationConfig simulation;
    FrameHandling frameHandling = FrameHandling::Drop;
    DisplaySettings display;
};

// Stable reason codes: "read-error" (field "startup"), "invalid-value",
// "duplicate-key" and "incomplete-group" (a missing key of the three-key
// alternation group). Missing independent keys produce no diagnostic.
struct StartupDiagnostic
{
    std::string field;
    std::string code;
};

struct StartupParseResult
{
    StartupSettings settings;
    std::vector<StartupDiagnostic> diagnostics;
};

// Decodes startup configuration bytes without any file I/O or Qt dependency.
// A read failure discards any partial bytes and returns every fallback value.
StartupParseResult parseStartup(std::string_view bytes, bool readFailed = false);

} // namespace chaos::simulation
