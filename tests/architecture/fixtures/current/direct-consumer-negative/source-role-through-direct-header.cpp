// Negative direct-consumer probe: the Simulation roles header and sourceRole must not be reachable.
// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/roles.h"

int main()
{
    const auto role = chaos::simulation::sourceRole(0, true);
    (void)role;
    return 0;
}
