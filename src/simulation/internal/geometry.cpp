// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/geometry.h"

#include <algorithm>

namespace chaos::simulation {

SimulationGeometry simulationGeometry(Frame frame, double av, int resolution)
{
    const Frame bounded = std::clamp<Frame>(frame, 0, finalFrame);
    const int level = resolution >= 1 ? resolution : 1;
    const double time = double(bounded) / framesPerSecond;
    SimulationGeometry geometry;
    geometry.sourceX = av * time;
    const Frame emitted = (Frame(level) * bounded + framesPerSecond - 1) / framesPerSecond;
    geometry.waves.reserve(static_cast<std::size_t>(emitted));
    for (Frame emission = 0; emission < emitted; ++emission) {
        const double emissionTime = double(emission) / double(level);
        const double radius = time - emissionTime;
        if (radius <= 0.0)
            continue;
        geometry.waves.push_back({emission, av * emissionTime, radius, level, emissionTime});
    }
    return geometry;
}

} // namespace chaos::simulation
