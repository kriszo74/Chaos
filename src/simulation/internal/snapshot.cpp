// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#include "chaos/simulation/snapshot.h"

#include "roles.h"

namespace chaos::simulation {

Classification classify(const Snapshot &snapshot, bool complementaryDisplay)
{
    Classification result;
    result.source = sourceRole(snapshot.frame, snapshot.alternating);
    result.shells.reserve(snapshot.waves.size());
    for (const WaveGeometry &wave : snapshot.waves) {
        result.shells.push_back(
            shellRole(wave, snapshot.alternating, complementaryDisplay));
    }
    return result;
}

} // namespace chaos::simulation
