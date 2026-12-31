// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/tools/preset.h"

namespace chaos::tools {

PresetReplayResult replayRevision(const PresetStore &store,
                                  const std::string &presetId,
                                  std::int64_t revision,
                                  const Scenario &scenario)
{
    PresetReplayResult result;
    const PresetGetResult found = getRevision(store, presetId, revision);
    if (!found.diagnostics.empty()) {
        result.diagnostics = found.diagnostics;
        return result;
    }
    result.preset = found.preset;

    Scenario effective = scenario;
    effective.frameHandling = found.preset.settings.frameHandling;
    effective.initialAv = found.preset.settings.av;
    effective.resolution = found.preset.settings.resolution;
    effective.alternating = found.preset.settings.alternatingExistence;
    effective.complementaryDisplay = found.preset.settings.complementaryDisplay;

    result.scenario = runScenario(effective);
    result.diagnostics = result.scenario.diagnostics;
    return result;
}

} // namespace chaos::tools
