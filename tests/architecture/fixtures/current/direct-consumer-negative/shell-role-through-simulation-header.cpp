// Negative direct-consumer probe: shellRole must not be reachable through simulation.h.
// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/simulation.h"

int main()
{
    const chaos::simulation::WaveGeometry wave{};
    const auto role = chaos::simulation::shellRole(wave, true, false);
    (void)role;
    return 0;
}
