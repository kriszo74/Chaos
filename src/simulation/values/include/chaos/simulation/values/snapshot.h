// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include "chaos/simulation/values/geometry.h"
#include "chaos/simulation/values/roles.h"

#include <cstdint>
#include <vector>

namespace chaos::simulation {

// Lifecycle phase of one simulation run.
enum class RunPhase { Stopped, Running, Paused, Held };

// Current visible/complementary phase of the alternating source.
enum class SourcePhase { Visible, Complementary };

// Owned, immutable observation of one simulation state. Every field is a value
// owned by the snapshot; it remains valid after later commands and after the
// producing Simulation is destroyed. It deliberately has no restore API.
struct Snapshot
{
    std::uint64_t runId = 0;
    std::uint64_t revision = 0;
    RunPhase phase = RunPhase::Stopped;
    Frame frame = 0;
    double av = 0.0;
    int resolution = 1;
    bool alternating = false;
    SourcePhase sourcePhase = SourcePhase::Visible;
    double sourceX = 0.0;
    std::vector<WaveGeometry> waves; // increasing emissionIndex k, zero-radius samples excluded
};

// Semantic roles classified from the snapshot's own values and flags.
struct Classification
{
    SourceRole source = SourceRole::Chosen;
    std::vector<ShellRole> shells;
};

} // namespace chaos::simulation
