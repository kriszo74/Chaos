// Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).
#pragma once

#include "chaos/simulation/roles.h"
#include "chaos/simulation/values/snapshot.h"

namespace chaos::simulation {

// Returns the source role plus one ordered shell role per snapshot wave using
// the snapshot's frame, alternating flag and wave resolutions. Classification
// never mutates the snapshot.
inline Classification classify(const Snapshot &snapshot, bool complementaryDisplay)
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
