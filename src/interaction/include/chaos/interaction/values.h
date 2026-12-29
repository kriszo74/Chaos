// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include "chaos/simulation/values/geometry.h"
#include "chaos/simulation/values/roles.h"
#include "chaos/simulation/values/snapshot.h"
#include "chaos/simulation/values/startup.h"

namespace chaos::interaction {

// Approved P2 observation values re-exported under Interaction names. Each
// alias names the exact Simulation value type; frame constants match.
using chaos::simulation::Frame;
using chaos::simulation::WaveGeometry;
using chaos::simulation::SourceRole;
using chaos::simulation::ShellRole;
using chaos::simulation::RunPhase;
using chaos::simulation::SourcePhase;
using chaos::simulation::Snapshot;
using chaos::simulation::Classification;
using chaos::simulation::FrameHandling;
using chaos::simulation::SimulationConfig;
using chaos::simulation::DisplaySettings;
using chaos::simulation::StartupSettings;
using chaos::simulation::StartupDiagnostic;

inline constexpr Frame framesPerSecond = chaos::simulation::framesPerSecond;
inline constexpr Frame finalFrame = chaos::simulation::finalFrame;

} // namespace chaos::interaction
