// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include "chaos/simulation/values/geometry.h"

#include <vector>

namespace chaos::simulation {

struct SimulationGeometry
{
    double sourceX = 0.0; // av * clampedFrame / framesPerSecond.
    std::vector<WaveGeometry> waves;
};

// Calculates emission geometry for a simulation frame and AV.
// The frame is clamped to [0, finalFrame] (0..600); resolution below 1 falls back
// to the default 1. sourceX = av * frame / 60. Shells are ordered by increasing
// emission index k = 0..count-1 for every shell satisfying k >= 0 && 60*k < N*frame;
// each has emissionTime = k/N, centerX = av * emissionTime, and
// radius = frame/60 - emissionTime > 0 (zero-radius boundary shells are excluded).
// With resolution omitted, N defaults to 1.
SimulationGeometry simulationGeometry(Frame frame, double av, int resolution = 1);

} // namespace chaos::simulation
