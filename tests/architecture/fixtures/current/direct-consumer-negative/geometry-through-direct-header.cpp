// Negative direct-consumer probe: the Simulation geometry header and helper must not be reachable.
// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/geometry.h"

int main()
{
    const auto geometry = chaos::simulation::simulationGeometry(0, 0.0);
    (void)geometry;
    return 0;
}
