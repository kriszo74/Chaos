// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include <cstdint>

namespace chaos::simulation {

// Signed 64-bit simulation frame counter.
using Frame = std::int64_t;

inline constexpr Frame framesPerSecond = 60;
inline constexpr Frame finalFrame = 600;

struct WaveGeometry
{
    Frame emission;        // Emission index k, ordered increasingly from 0.
    double centerX;        // av * emissionTime.
    double radius;         // Elapsed time minus emissionTime; strictly positive.
    int resolution = 1;    // Effective N used to sample this shell.
    double emissionTime = 0.0; // k / effective N.
};

} // namespace chaos::simulation
