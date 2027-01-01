// Negative direct-consumer probe: sourceRole must not be reachable through simulation.h.
// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/simulation.h"

int main()
{
    const auto role = chaos::simulation::sourceRole(0, true);
    (void)role;
    return 0;
}
