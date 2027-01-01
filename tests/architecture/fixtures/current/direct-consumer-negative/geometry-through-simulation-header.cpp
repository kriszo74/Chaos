// Negative direct-consumer probe: simulationGeometry must not be reachable through simulation.h.
// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/simulation.h"

int main()
{
    const auto geometry = chaos::simulation::simulationGeometry(0, 0.0);
    (void)geometry;
    return 0;
}
