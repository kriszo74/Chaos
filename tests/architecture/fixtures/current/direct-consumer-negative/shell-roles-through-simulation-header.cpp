// Negative direct-consumer probe: shellRoles must not be reachable through simulation.h.
// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/simulation.h"

int main()
{
    const auto roles = chaos::simulation::shellRoles(chaos::simulation::SimulationGeometry{}, true, false);
    (void)roles;
    return 0;
}
